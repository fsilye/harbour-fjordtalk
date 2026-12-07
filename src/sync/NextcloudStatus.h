// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_NEXTCLOUDSTATUS_H
#define FJORDTALK_NEXTCLOUDSTATUS_H

#include "core/WorkingHours.h"

#include <QDateTime>
#include <QObject>

class NextcloudAccount;
class NextcloudClient;
class ServerStatuses;
struct NextcloudReply;

// Status from Nextcloud (Settings): sets the Mattermost status on
// every server the user is logged in to (ServerStatuses) by the user's
// working hours and absence in Nextcloud (Personal settings → Availability).
// The app calls check() every 5 minutes (a background job); Nextcloud itself
// is asked every FetchMinutes.
//
// - Outside working hours and while absent: Away (AutoAway).
// - While absent the custom status is Vacation (CustomStatus::applyAbsence).
// QML: "nextcloudStatus".
class NextcloudStatus : public QObject
{
    Q_OBJECT
    // "working", "off" (outside working hours), "absent", "nohours" (no
    // working hours in Nextcloud), or "" before the first answer.
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)

public:
    static constexpr int FetchMinutes = 15;

    NextcloudStatus(NextcloudClient *client, NextcloudAccount *account,
                    ServerStatuses *servers, QObject *parent = nullptr);

    QString state() const;
    QString errorText() const;

    Q_INVOKABLE void check();
    // Starts over, also when a check is under way (another server).
    void recheck();
    // Forgets what Nextcloud said (another login, or none).
    void forget();
    // Takes back the Away and the Vacation set here (turned off).
    void release();

signals:
    void stateChanged();
    void errorTextChanged();
    // The check is over, whatever the result: the servers have answered.
    void finished();

private:
    bool needsFetch() const;
    void fetchHours();
    void onHours(const NextcloudReply &reply);
    void fetchAbsence();
    void onAbsence(const NextcloudReply &reply);
    void fetchFailed(const NextcloudReply &reply);
    void apply();
    QString currentState(const QDateTime &now) const;
    QString offPeriod(const QDateTime &now) const;
    void finishWhenSettled();
    void finish();
    void setState(const QString &state);
    void setErrorText(const QString &text);

    NextcloudClient *m_client;
    NextcloudAccount *m_account;
    ServerStatuses *m_servers;
    WorkingHours m_hours;
    QDateTime m_absenceStart; // invalid: not absent
    QDateTime m_absenceEnd;
    QDateTime m_fetched; // invalid: nothing known yet
    QString m_state;
    QString m_errorText;
    int m_check = 0; // replies to an earlier check are ignored
    bool m_checking = false;
    bool m_applying = false; // waiting for the Mattermost servers
};

#endif // FJORDTALK_NEXTCLOUDSTATUS_H
