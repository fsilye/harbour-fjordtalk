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

// A working period started or ended (or the day changed): apply now.
void WorkingHoursStatus::checkPeriod()
{
    if (!m_userId.isEmpty() && wantedKey() != m_periodKey)
        sync();
}

void WorkingHoursStatus::apply(const QJsonObject &current)
{
    const QJsonObject status = wanted();
    m_periodKey = wantedKey();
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

QString WorkingHoursStatus::settingsKey() const
{
    const QByteArray who = m_api->server().toString().toUtf8() + '|' + m_userId.toUtf8();
    return QStringLiteral("workingHoursStatus/")
           + QString::fromLatin1(QCryptographicHash::hash(who, QCryptographicHash::Md5).toHex());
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
