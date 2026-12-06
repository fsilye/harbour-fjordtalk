// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "NextcloudStatus.h"
#include "auth/AccountStore.h"
#include "auth/NextcloudAccount.h"
#include "models/CustomStatus.h"
#include "network/ApiClient.h"
#include "network/NextcloudClient.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QXmlStreamReader>

namespace {

const QString MyStatusPath = QStringLiteral("/api/v4/users/me/status");
const QString AwayPeriodKey = QStringLiteral("awayPeriod");
const QString AwaySetKey = QStringLiteral("awaySet");

const QByteArray AvailabilityQuery = QByteArrayLiteral(
    "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
    "<d:propfind xmlns:d=\"DAV:\" xmlns:c=\"urn:ietf:params:xml:ns:caldav\">"
    "<d:prop><c:calendar-availability/></d:prop></d:propfind>");

QString encoded(const QString &userId)
{
    return QString::fromLatin1(QUrl::toPercentEncoding(userId));
}

// The working hours are a property of the user's scheduling inbox.
QString inboxPath(const QString &userId)
{
    return QStringLiteral("/remote.php/dav/calendars/") + encoded(userId)
           + QStringLiteral("/inbox/");
}

QString absencePath(const QString &userId)
{
    return QStringLiteral("/ocs/v2.php/apps/dav/api/v1/outOfOffice/") + encoded(userId)
           + QStringLiteral("/now?format=json");
}

QString availabilityIn(const QByteArray &xml)
{
    QXmlStreamReader reader(xml);
    while (!reader.atEnd()) {
        if (reader.readNext() == QXmlStreamReader::StartElement
            && reader.name() == QLatin1String("calendar-availability"))
            return reader.readElementText(QXmlStreamReader::SkipChildElements);
    }
    return QString();
}

QDateTime momentIn(const QJsonObject &object, const char *key)
{
    const double seconds = object.value(QLatin1String(key)).toDouble();
    return seconds > 0 ? QDateTime::fromMSecsSinceEpoch(qint64(seconds) * 1000, Qt::UTC)
                       : QDateTime();
}

} // namespace

NextcloudStatus::NextcloudStatus(ApiClient *api, NextcloudClient *client,
                                 NextcloudAccount *account, CustomStatus *customStatus,
                                 QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_client(client)
    , m_account(account)
    , m_customStatus(customStatus)
{
}

QString NextcloudStatus::state() const
{
    return m_state;
}

QString NextcloudStatus::errorText() const
{
    return m_errorText;
}

void NextcloudStatus::setUserId(const QString &userId)
{
    m_userId = userId;
    finish();
}

void NextcloudStatus::check()
{
    if (m_checking)
        return;
    m_checking = true;
    const int check = ++m_check;
    if (!needsFetch()) {
        apply();
        return;
    }
    m_account->withAccessToken([this, check](const QString &token) {
        if (check != m_check)
            return;
        if (token.isEmpty())
            apply(); // with what is known; the account tells what is wrong
        else
            fetchHours(token, check);
    });
}

void NextcloudStatus::forget()
{
    finish();
    m_hours = WorkingHours();
    m_absenceStart = QDateTime();
    m_absenceEnd = QDateTime();
    m_fetched = QDateTime();
    setState(QString());
    setErrorText(QString());
}

void NextcloudStatus::release()
{
    finish();
    if (m_userId.isEmpty())
        return;
    m_customStatus->applyAbsence(m_userId, QString());
    applyPresence(QString());
}

bool NextcloudStatus::needsFetch() const
{
    return !m_fetched.isValid()
           || m_fetched.secsTo(QDateTime::currentDateTimeUtc()) >= FetchMinutes * 60;
}

void NextcloudStatus::fetchHours(const QString &token, int check)
{
    m_client->propfind(m_account->server(), inboxPath(m_account->userId()), token,
                       AvailabilityQuery, [this, token, check](const NextcloudReply &reply) {
                           if (check == m_check)
                               onHours(reply, token, check);
                       });
}

void NextcloudStatus::onHours(const NextcloudReply &reply, const QString &token, int check)
{
    if (!reply.ok()) {
        fetchFailed(reply);
        return;
    }
    m_hours = WorkingHours::fromICalendar(availabilityIn(reply.body));
    fetchAbsence(token, check);
}

void NextcloudStatus::fetchAbsence(const QString &token, int check)
{
    m_client->getOcs(m_account->server(), absencePath(m_account->userId()), token,
                     [this, check](const NextcloudReply &reply) {
                         if (check == m_check)
                             onAbsence(reply);
                     });
}

// 404: no absence now (or a Nextcloud too old to know about absences).
void NextcloudStatus::onAbsence(const NextcloudReply &reply)
{
    if (!reply.ok() && reply.status != 404) {
        fetchFailed(reply);
        return;
    }
    const QJsonObject data = QJsonDocument::fromJson(reply.body)
                                 .object()
                                 .value(QStringLiteral("ocs"))
                                 .toObject()
                                 .value(QStringLiteral("data"))
                                 .toObject();
    m_absenceStart = momentIn(data, "startDate");
    m_absenceEnd = momentIn(data, "endDate");
    m_fetched = QDateTime::currentDateTimeUtc();
    setErrorText(QString());
    apply();
}

// What is already known still counts.
void NextcloudStatus::fetchFailed(const NextcloudReply &reply)
{
    if (reply.status == 401)
        m_account->expireAccessToken();
    setErrorText(tr("Could not read the working hours from Nextcloud: %1")
                     .arg(reply.errorText.isEmpty() ? QString::number(reply.status)
                                                    : reply.errorText));
    apply();
}

void NextcloudStatus::apply()
{
    if (!m_fetched.isValid() || m_userId.isEmpty()) {
        finish();
        return;
    }
    const QDateTime now = QDateTime::currentDateTimeUtc();
    setState(currentState(now));
    const QString period = offPeriod(now);
    m_customStatus->applyAbsence(m_userId, m_state == QLatin1String("absent") ? period
                                                                              : QString());
    applyPresence(period);
}

QString NextcloudStatus::currentState(const QDateTime &now) const
{
    if (m_absenceStart.isValid() && m_absenceStart <= now && now <= m_absenceEnd)
        return QStringLiteral("absent");
    if (m_hours.isEmpty())
        return QStringLiteral("nohours");
    return m_hours.contains(now) ? QStringLiteral("working") : QStringLiteral("off");
}

// Names the time off that now belongs to; "" when it is none.
QString NextcloudStatus::offPeriod(const QDateTime &now) const
{
    const QString state = currentState(now);
    if (state == QLatin1String("absent"))
        return QStringLiteral("absent-%1").arg(m_absenceStart.toMSecsSinceEpoch());
    if (state == QLatin1String("off"))
        return QStringLiteral("off-%1").arg(m_hours.lastEnd(now).toMSecsSinceEpoch());
    return QString();
}

void NextcloudStatus::applyPresence(const QString &offPeriod)
{
    const bool done = offPeriod.isEmpty() ? !stored(AwaySetKey).toBool()
                                          : stored(AwayPeriodKey).toString() == offPeriod;
    if (done) {
        finish();
        return;
    }
    const int check = m_check;
    m_api->get(MyStatusPath, [this, check, offPeriod](const ApiResponse &response) {
        if (check == m_check)
            onPresence(response, offPeriod);
    });
}

void NextcloudStatus::onPresence(const ApiResponse &response, const QString &offPeriod)
{
    if (!response.ok()) {
        finish();
        return;
    }
    const QString status = response.json.object().value(QStringLiteral("status")).toString();
    if (!offPeriod.isEmpty() && status == QLatin1String("online")) {
        putPresence(QStringLiteral("away"), [this, offPeriod]() {
            store(AwayPeriodKey, offPeriod);
            store(AwaySetKey, true);
        });
    } else if (offPeriod.isEmpty() && status == QLatin1String("away")) {
        putPresence(QStringLiteral("online"), [this]() { store(AwaySetKey, false); });
    } else {
        if (offPeriod.isEmpty())
            store(AwaySetKey, false); // the user chose another status meanwhile
        finish();
    }
}

void NextcloudStatus::putPresence(const QString &status, std::function<void()> done)
{
    const int check = m_check;
    const QJsonObject body{{QStringLiteral("user_id"), m_userId},
                           {QStringLiteral("status"), status}};
    m_api->put(QStringLiteral("/api/v4/users/%1/status").arg(m_userId), body,
               [this, check, done](const ApiResponse &response) {
                   if (check != m_check)
                       return;
                   if (response.ok())
                       done();
                   finish();
               });
}

void NextcloudStatus::finish()
{
    ++m_check;
    if (!m_checking)
        return;
    m_checking = false;
    emit finished();
}

QVariant NextcloudStatus::stored(const QString &key) const
{
    return QSettings(AccountStore::settingsPath(), QSettings::IniFormat)
        .value(QStringLiteral("nextcloudStatus/%1/%2").arg(m_userId, key));
}

void NextcloudStatus::store(const QString &key, const QVariant &value)
{
    QSettings(AccountStore::settingsPath(), QSettings::IniFormat)
        .setValue(QStringLiteral("nextcloudStatus/%1/%2").arg(m_userId, key), value);
}

void NextcloudStatus::setState(const QString &state)
{
    if (m_state == state)
        return;
    m_state = state;
    emit stateChanged();
}

void NextcloudStatus::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
