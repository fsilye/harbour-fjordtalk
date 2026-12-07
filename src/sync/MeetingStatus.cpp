// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "MeetingStatus.h"
#include "ServerStatuses.h"
#include "auth/NextcloudAccount.h"
#include "core/CalendarEvents.h"
#include "core/DavXml.h"
#include "models/NextcloudCalendars.h"
#include "network/NextcloudClient.h"

namespace {

const QByteArray AddressesQuery = QByteArrayLiteral(
    "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
    "<d:propfind xmlns:d=\"DAV:\" xmlns:c=\"urn:ietf:params:xml:ns:caldav\">"
    "<d:prop><c:calendar-user-address-set/></d:prop></d:propfind>");

// The events of the minute from now on; the server works out repeating
// events (expand) and gives all times in UTC.
QByteArray meetingsQuery(const QDateTime &now)
{
    const QString format = QStringLiteral("yyyyMMdd'T'HHmmss'Z'");
    const QString range = QStringLiteral("start=\"%1\" end=\"%2\"")
                              .arg(now.toString(format), now.addSecs(60).toString(format));
    return QStringLiteral(
               "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
               "<c:calendar-query xmlns:d=\"DAV:\" xmlns:c=\"urn:ietf:params:xml:ns:caldav\">"
               "<d:prop><c:calendar-data><c:expand %1/></c:calendar-data></d:prop>"
               "<c:filter><c:comp-filter name=\"VCALENDAR\"><c:comp-filter name=\"VEVENT\">"
               "<c:time-range %1/></c:comp-filter></c:comp-filter></c:filter>"
               "</c:calendar-query>")
        .arg(range)
        .toUtf8();
}

} // namespace

MeetingStatus::MeetingStatus(NextcloudClient *client, NextcloudAccount *account,
                             NextcloudCalendars *calendars, ServerStatuses *servers,
                             QObject *parent)
    : QObject(parent)
    , m_client(client)
    , m_account(account)
    , m_calendars(calendars)
    , m_servers(servers)
{
    connect(servers, &ServerStatuses::settled, this, [this]() {
        if (m_applying)
            finish();
    });
}

QString MeetingStatus::state() const
{
    return m_state;
}

QDateTime MeetingStatus::until() const
{
    return m_until;
}

QString MeetingStatus::errorText() const
{
    return m_errorText;
}

void MeetingStatus::check()
{
    if (m_checking)
        return;
    m_checking = true;
    ++m_check;
    m_now = QDateTime::currentDateTimeUtc();
    m_latestEnd = QDateTime();
    m_failed = false;
    if (!m_servers->hasServers() || !m_account->loggedIn())
        finish();
    else if (m_calendars->chosen().isEmpty())
        apply();
    else if (m_addressesKnown)
        fetchMeetings();
    else
        fetchAddresses();
}

void MeetingStatus::recheck()
{
    finish();
    check();
}

void MeetingStatus::forget()
{
    finish();
    m_addresses.clear();
    m_addressesKnown = false;
    setState(QString());
    setErrorText(QString());
}

void MeetingStatus::release()
{
    finish();
    setState(QString());
    setErrorText(QString());
    m_servers->applyMeeting(QDateTime());
}

void MeetingStatus::fetchAddresses()
{
    const int check = m_check;
    m_client->propfind(m_account->server(), m_account->principalPath(),
                       m_account->authorization(), 0, AddressesQuery,
                       [this, check](const NextcloudReply &reply) {
                           if (check == m_check)
                               onAddresses(reply);
                       });
}

void MeetingStatus::onAddresses(const NextcloudReply &reply)
{
    if (!reply.ok()) {
        fetchFailed(reply);
        finish();
        return;
    }
    m_addresses.clear();
    for (const DavResource &resource : DavXml::resources(reply.body))
        m_addresses += resource.addresses;
    m_addressesKnown = true;
    fetchMeetings();
}

void MeetingStatus::fetchMeetings()
{
    const int check = m_check;
    const QStringList calendars = m_calendars->chosen();
    const QByteArray query = meetingsQuery(m_now);
    m_waiting = calendars.size();
    for (const QString &calendar : calendars) {
        m_client->report(m_account->server(),
                         m_account->calendarHomePath() + calendar + QLatin1Char('/'),
                         m_account->authorization(), query,
                         [this, check](const NextcloudReply &reply) {
                             if (check == m_check)
                                 onMeetings(reply);
                         });
    }
}

// 404: the calendar was deleted in Nextcloud.
void MeetingStatus::onMeetings(const NextcloudReply &reply)
{
    if (!reply.ok() && reply.status != 404)
        fetchFailed(reply);
    for (const DavResource &resource : DavXml::resources(reply.body)) {
        const QString data = resource.texts.value(QStringLiteral("calendar-data"));
        for (const Meeting &meeting : CalendarEvents::meetings(data, m_addresses)) {
            if (meeting.start <= m_now && m_now < meeting.end
                && (!m_latestEnd.isValid() || meeting.end > m_latestEnd))
                m_latestEnd = meeting.end;
        }
    }
    if (--m_waiting > 0)
        return;
    if (!m_failed)
        setErrorText(QString());
    // A calendar that did not answer may have the meeting known so far.
    if (m_failed && !m_latestEnd.isValid())
        finish();
    else
        apply();
}

void MeetingStatus::apply()
{
    if (m_calendars->chosen().isEmpty())
        setState(QStringLiteral("nocalendars"));
    else
        setState(m_latestEnd.isValid() ? QStringLiteral("meeting") : QStringLiteral("free"),
                 m_latestEnd);
    m_servers->applyMeeting(m_latestEnd);
    finishWhenSettled();
}

void MeetingStatus::fetchFailed(const NextcloudReply &reply)
{
    m_failed = true;
    if (reply.status == 401)
        m_account->reject(); // which tells the user
    else
        setErrorText(
            tr("Could not read the calendars from Nextcloud: %1").arg(reply.problem()));
}

// finished() lets the phone sleep, so the servers must have answered first.
void MeetingStatus::finishWhenSettled()
{
    m_applying = m_servers->busy();
    if (!m_applying)
        finish();
}

void MeetingStatus::finish()
{
    ++m_check;
    m_applying = false;
    if (!m_checking)
        return;
    m_checking = false;
    emit finished();
}

void MeetingStatus::setState(const QString &state, const QDateTime &until)
{
    if (m_state == state && m_until == until)
        return;
    m_state = state;
    m_until = until;
    emit stateChanged();
}

void MeetingStatus::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
