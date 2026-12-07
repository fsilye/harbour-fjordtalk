// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_MEETINGSTATUS_H
#define FJORDTALK_MEETINGSTATUS_H

#include <QDateTime>
#include <QObject>
#include <QStringList>

class NextcloudAccount;
class NextcloudCalendars;
class NextcloudClient;
class ServerStatuses;
struct NextcloudReply;

// In a meeting from the Nextcloud calendar (Settings): while one of the
// chosen calendars (NextcloudCalendars) has a meeting now - see
// CalendarEvents for what counts - the custom status on every
// Mattermost server the user is logged in to (ServerStatuses) is In a
// meeting, until the end of the meeting (CustomStatus::applyMeeting). The app calls check() every 5 minutes (a
// background job). Only the times of the meetings are used, and nothing of
// them is saved but the end. QML: "meetingStatus".
class MeetingStatus : public QObject
{
    Q_OBJECT
    // "meeting", "free", "nocalendars" (none is chosen), or "" before the
    // first answer.
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(QDateTime until READ until NOTIFY stateChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)

public:
    MeetingStatus(NextcloudClient *client, NextcloudAccount *account,
                  NextcloudCalendars *calendars, ServerStatuses *servers,
                  QObject *parent = nullptr);

    QString state() const;
    QDateTime until() const;
    QString errorText() const;

    Q_INVOKABLE void check();
    // Starts over, also when a check is under way (another choice
    // or server).
    void recheck();
    // Forgets what Nextcloud said (another login, or none).
    void forget();
    // Takes back the status set here (turned off).
    void release();

signals:
    void stateChanged();
    void errorTextChanged();
    // The check is over, whatever the result: the servers have answered.
    void finished();

private:
    void fetchAddresses();
    void onAddresses(const NextcloudReply &reply);
    void fetchMeetings();
    void onMeetings(const NextcloudReply &reply);
    void apply();
    void fetchFailed(const NextcloudReply &reply);
    void finishWhenSettled();
    void finish();
    void setState(const QString &state, const QDateTime &until = QDateTime());
    void setErrorText(const QString &text);

    NextcloudClient *m_client;
    NextcloudAccount *m_account;
    NextcloudCalendars *m_calendars;
    ServerStatuses *m_servers;
    QStringList m_addresses; // the user's own, to know a declined invitation
    QString m_state;
    QDateTime m_until;       // invalid: not in a meeting
    QDateTime m_now;         // of the check under way, as are:
    QDateTime m_latestEnd;
    int m_waiting = 0; // calendars that have not answered
    bool m_failed = false;
    bool m_checking = false;
    bool m_applying = false; // waiting for the Mattermost servers
    bool m_addressesKnown = false;
    int m_check = 0; // replies to an earlier check are ignored
    QString m_errorText;
};

#endif // FJORDTALK_MEETINGSTATUS_H
