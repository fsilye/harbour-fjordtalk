// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "WorkingHoursStatus.h"
#include "auth/AccountStore.h"
#include "core/WorkingHours.h"
#include "network/ApiClient.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QJsonDocument>
#include <QSettings>
#include <QTime>

namespace {

const QString MePath = QStringLiteral("/api/v4/users/me");
const QString CustomStatusPath = QStringLiteral("/api/v4/users/me/status/custom");
const QString MyStatusPath = QStringLiteral("/api/v4/users/me/status");
const QString AwayPeriodGroup = QStringLiteral("workingHoursAwayPeriod");
const QString AwaySetGroup = QStringLiteral("workingHoursAwaySet");
const QString OfficeEmoji = QStringLiteral("office");
const QString HomeEmoji = QStringLiteral("house_with_garden");

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

// A custom status past its expires_at is gone for Mattermost too.
bool expired(const QJsonObject &status)
{
    const QDateTime expires =
        QDateTime::fromString(text(status, "expires_at"), Qt::ISODate);
    // "0001-01-01T00:00:00Z" means it does not expire.
    return expires.isValid() && expires.toMSecsSinceEpoch() > 0
           && expires < QDateTime::currentDateTimeUtc();
}

// The same status as far as the user can see: emoji and text.
bool sameStatus(const QJsonObject &a, const QJsonObject &b)
{
    return text(a, "emoji") == text(b, "emoji") && text(a, "text") == text(b, "text");
}

} // namespace

WorkingHoursStatus::WorkingHoursStatus(ApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
    m_resync.setInterval(ResyncMinutes * 60 * 1000);
    m_minute.setInterval(60 * 1000);
    connect(&m_resync, &QTimer::timeout, this, &WorkingHoursStatus::sync);
    connect(&m_minute, &QTimer::timeout, this, &WorkingHoursStatus::checkPeriod);
}

void WorkingHoursStatus::start()
{
    stop();
    if (!m_api->server().isValid() || m_api->token().isEmpty())
        return;
    m_resync.start();
    m_minute.start();
    sync();
}

void WorkingHoursStatus::stop()
{
    ++m_request;
    m_resync.stop();
    m_minute.stop();
    m_hours.clear();
    m_userId.clear();
    m_periodKey.clear();
}

void WorkingHoursStatus::sync()
{
    if (!m_resync.isActive())
        return;
    const int request = ++m_request;
    m_api->get(MePath, [this, request](const ApiResponse &response) { onMe(response, request); });
}

void WorkingHoursStatus::onMe(const ApiResponse &response, int request)
{
    if (request != m_request || !response.ok())
        return;
    const QJsonObject me = response.json.object();
    const QJsonObject props = me.value(QStringLiteral("props")).toObject();
    m_userId = text(me, "id");
    m_hours = WorkingHours::fromJson(text(props, WorkingHours::PropKey));
    QJsonObject current = QJsonDocument::fromJson(text(props, "customStatus").toUtf8()).object();
    if (expired(current) || (text(current, "emoji").isEmpty() && text(current, "text").isEmpty()))
        current = QJsonObject();
    apply(current);
}

QJsonObject WorkingHoursStatus::wanted() const
{
    const QDateTime now = QDateTime::currentDateTime();
    const int day = now.date().dayOfWeek() - 1; // Monday = 0
    if (day < 0 || day >= m_hours.size())
        return QJsonObject();
    const QVariantMap hours = m_hours.at(day).toMap();
    const QTime start = QTime::fromString(hours.value(QStringLiteral("start")).toString(),
                                          QStringLiteral("HH:mm"));
    const QTime end = QTime::fromString(hours.value(QStringLiteral("end")).toString(),
                                        QStringLiteral("HH:mm"));
    if (!hours.value(QStringLiteral("enabled")).toBool() || !start.isValid() || !end.isValid()
        || now.time() < start || now.time() >= end)
        return QJsonObject();
    const bool home = hours.value(QStringLiteral("place")).toString() == QLatin1String("home");
    const QString until = end.toString(QStringLiteral("HH:mm"));
    const QDateTime expires(now.date(), end);
    return QJsonObject{
        {QStringLiteral("emoji"), home ? HomeEmoji : OfficeEmoji},
        {QStringLiteral("text"), home ? tr("Working from home until %1").arg(until)
                                      : tr("At the office until %1").arg(until)},
        {QStringLiteral("duration"), QStringLiteral("date_and_time")},
        {QStringLiteral("expires_at"), expires.toUTC().toString(Qt::ISODate)}};
}

QString WorkingHoursStatus::wantedKey() const
{
    const QJsonObject status = wanted();
    return text(status, "emoji") + QLatin1Char('|') + text(status, "text");
}

QString WorkingHoursStatus::offPeriod() const
{
    if (!wanted().isEmpty())
        return QString();
    const QDateTime now = QDateTime::currentDateTime();
    const int day = now.date().dayOfWeek() - 1;
    const QVariantMap hours = m_hours.value(day).toMap();
    const QTime start = QTime::fromString(hours.value(QStringLiteral("start")).toString(),
                                          QStringLiteral("HH:mm"));
    QString part = QStringLiteral("off");
    if (hours.value(QStringLiteral("enabled")).toBool() && start.isValid())
        part = now.time() < start ? QStringLiteral("before") : QStringLiteral("after");
    return now.date().toString(Qt::ISODate) + QLatin1Char(':') + part;
}

QString WorkingHoursStatus::periodKey() const
{
    return wantedKey() + QLatin1Char('#') + offPeriod();
}

// A working period started or ended (or the day changed): apply now.
void WorkingHoursStatus::checkPeriod()
{
    if (!m_userId.isEmpty() && periodKey() != m_periodKey)
        sync();
}

void WorkingHoursStatus::applyPresence()
{
    const int request = m_request;
    m_api->get(MyStatusPath, [this, request](const ApiResponse &response) {
        onPresence(response, request);
    });
}

void WorkingHoursStatus::onPresence(const ApiResponse &response, int request)
{
    if (request != m_request || !response.ok())
        return;
    const QString status = text(response.json.object(), "status");
    const QString off = offPeriod();
    if (off.isEmpty()) {
        // Work begins: undo FjordTalk's own Away only.
        if (status == QLatin1String("away") && stored(AwaySetGroup).toBool())
            putPresence(QStringLiteral("online"), [this]() { store(AwaySetGroup, false); });
        else if (status != QLatin1String("away"))
            store(AwaySetGroup, false);
        return;
    }
    if (stored(AwayPeriodGroup).toString() == off)
        return; // already done for this period; the user may have chosen otherwise
    store(AwayPeriodGroup, off);
    if (status == QLatin1String("online"))
        putPresence(QStringLiteral("away"), [this]() { store(AwaySetGroup, true); });
}

void WorkingHoursStatus::putPresence(const QString &status, std::function<void()> done)
{
    const int request = m_request;
    const QJsonObject body{{QStringLiteral("user_id"), m_userId},
                           {QStringLiteral("status"), status}};
    m_api->put(QStringLiteral("/api/v4/users/%1/status").arg(m_userId), body,
               [this, request, done](const ApiResponse &response) {
                   if (request == m_request && response.ok())
                       done();
               });
}

void WorkingHoursStatus::apply(const QJsonObject &current)
{
    const QJsonObject status = wanted();
    m_periodKey = periodKey();
    applyPresence();
    const bool mine = !current.isEmpty() && sameStatus(current, lastSet());
    if (!current.isEmpty() && !mine)
        return; // the user's own custom status
    if (status.isEmpty()) {
        if (mine) {
            m_api->deleteResource(CustomStatusPath, [](const ApiResponse &) {});
            rememberSet(QJsonObject());
        }
        return;
    }
    if (mine && sameStatus(current, status))
        return;
    const int request = m_request;
    m_api->put(CustomStatusPath, status, [this, request, status](const ApiResponse &response) {
        if (request == m_request && response.ok())
            rememberSet(status);
    });
}

QString WorkingHoursStatus::settingsKey(const QString &group) const
{
    const QByteArray who = m_api->server().toString().toUtf8() + '|' + m_userId.toUtf8();
    return group + QLatin1Char('/')
           + QString::fromLatin1(QCryptographicHash::hash(who, QCryptographicHash::Md5).toHex());
}

QVariant WorkingHoursStatus::stored(const QString &group) const
{
    return QSettings(AccountStore::settingsPath(), QSettings::IniFormat).value(settingsKey(group));
}

void WorkingHoursStatus::store(const QString &group, const QVariant &value)
{
    QSettings(AccountStore::settingsPath(), QSettings::IniFormat)
        .setValue(settingsKey(group), value);
}

QJsonObject WorkingHoursStatus::lastSet() const
{
    const QString json = QSettings(AccountStore::settingsPath(), QSettings::IniFormat)
                             .value(settingsKey())
                             .toString();
    return QJsonDocument::fromJson(json.toUtf8()).object();
}

void WorkingHoursStatus::rememberSet(const QJsonObject &status)
{
    QSettings settings(AccountStore::settingsPath(), QSettings::IniFormat);
    if (status.isEmpty())
        settings.remove(settingsKey());
    else
        settings.setValue(settingsKey(), QString::fromUtf8(
                                             QJsonDocument(status).toJson(QJsonDocument::Compact)));
}
