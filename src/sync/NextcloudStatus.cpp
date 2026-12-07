// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "NextcloudStatus.h"
#include "ServerStatuses.h"
#include "auth/NextcloudAccount.h"
#include "core/DavXml.h"
#include "network/NextcloudClient.h"

#include <QJsonObject>

namespace {

const QByteArray AvailabilityQuery = QByteArrayLiteral(
    "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
    "<d:propfind xmlns:d=\"DAV:\" xmlns:c=\"urn:ietf:params:xml:ns:caldav\">"
    "<d:prop><c:calendar-availability/></d:prop></d:propfind>");

QString encoded(const QString &userId)
{
    return QString::fromLatin1(QUrl::toPercentEncoding(userId));
}

QString absencePath(const QString &userId)
{
    return QStringLiteral("/ocs/v2.php/apps/dav/api/v1/outOfOffice/") + encoded(userId)
           + QStringLiteral("/now?format=json");
}

QString availabilityIn(const QByteArray &xml)
{
    const QList<DavResource> resources = DavXml::resources(xml);
    return resources.isEmpty()
               ? QString()
               : resources.first().texts.value(QStringLiteral("calendar-availability"));
}

QDateTime momentIn(const QJsonObject &object, const char *key)
{
    const double seconds = object.value(QLatin1String(key)).toDouble();
    return seconds > 0 ? QDateTime::fromMSecsSinceEpoch(qint64(seconds) * 1000, Qt::UTC)
                       : QDateTime();
}

} // namespace

NextcloudStatus::NextcloudStatus(NextcloudClient *client, NextcloudAccount *account,
                                 ServerStatuses *servers, QObject *parent)
    : QObject(parent)
    , m_client(client)
    , m_account(account)
    , m_servers(servers)
{
    connect(servers, &ServerStatuses::settled, this, [this]() {
        if (m_applying)
            finish();
    });
}

QString NextcloudStatus::state() const
{
    return m_state;
}

QString NextcloudStatus::errorText() const
{
    return m_errorText;
}

void NextcloudStatus::check()
{
    if (m_checking)
        return;
    m_checking = true;
    ++m_check;
    if (needsFetch() && m_account->loggedIn())
        fetchHours();
    else
        apply();
}

void NextcloudStatus::recheck()
{
    finish();
    check();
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
    m_servers->applyTimeOff(QString(), false);
}

bool NextcloudStatus::needsFetch() const
{
    return !m_fetched.isValid()
           || m_fetched.secsTo(QDateTime::currentDateTimeUtc()) >= FetchMinutes * 60;
}

void NextcloudStatus::fetchHours()
{
    const int check = m_check;
    // The working hours are a property of the user's scheduling inbox.
    m_client->propfind(m_account->server(),
                       m_account->calendarHomePath() + QStringLiteral("inbox/"),
                       m_account->authorization(), 0, AvailabilityQuery,
                       [this, check](const NextcloudReply &reply) {
                           if (check == m_check)
                               onHours(reply);
                       });
}

void NextcloudStatus::onHours(const NextcloudReply &reply)
{
    if (!reply.ok()) {
        fetchFailed(reply);
        return;
    }
    m_hours = WorkingHours::fromICalendar(availabilityIn(reply.body));
    fetchAbsence();
}

void NextcloudStatus::fetchAbsence()
{
    const int check = m_check;
    m_client->getOcs(m_account->server(), absencePath(m_account->userId()),
                     m_account->authorization(), [this, check](const NextcloudReply &reply) {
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
    const QJsonObject data = reply.ocsData();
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
        m_account->reject(); // which tells the user
    else
        setErrorText(tr("Could not read the working hours from Nextcloud: %1")
                         .arg(reply.problem()));
    apply();
}

void NextcloudStatus::apply()
{
    if (!m_fetched.isValid() || !m_servers->hasServers()) {
        finish();
        return;
    }
    const QDateTime now = QDateTime::currentDateTimeUtc();
    setState(currentState(now));
    m_servers->applyTimeOff(offPeriod(now), m_state == QLatin1String("absent"));
    finishWhenSettled();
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

// finished() lets the phone sleep, so the servers must have answered first.
void NextcloudStatus::finishWhenSettled()
{
    m_applying = m_servers->busy();
    if (!m_applying)
        finish();
}

void NextcloudStatus::finish()
{
    ++m_check;
    m_applying = false;
    if (!m_checking)
        return;
    m_checking = false;
    emit finished();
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
