// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_NEXTCLOUDSTATUS_H
#define FJORDTALK_NEXTCLOUDSTATUS_H

#include "core/WorkingHours.h"

#include <QDateTime>
#include <QObject>
#include <QVariant>

#include <functional>

class ApiClient;
class CustomStatus;
class NextcloudAccount;
class NextcloudClient;
struct ApiResponse;
struct NextcloudReply;

// Status from Nextcloud (Settings): sets the Mattermost status on the
// active server by the user's working hours and absence in Nextcloud
// (Personal settings → Availability). The app calls check() every 5 minutes
// (a background job); Nextcloud itself is asked every FetchMinutes.
//
// - Outside working hours and while absent: Online becomes Away, once per
//   such period, so a status the user picks afterwards stays.
// - Back at work: an Away set here becomes Online again.
// - While absent the custom status is Vacation (CustomStatus::applyAbsence).
// Do Not Disturb and Offline are never changed. QML: "nextcloudStatus".
class NextcloudStatus : public QObject
{
    Q_OBJECT
    // "working", "off" (outside working hours), "absent", "nohours" (no
    // working hours in Nextcloud), or "" before the first answer.
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)

public:
    static constexpr int FetchMinutes = 15;

    NextcloudStatus(ApiClient *api, NextcloudClient *client, NextcloudAccount *account,
                    CustomStatus *customStatus, QObject *parent = nullptr);

    QString state() const;
    QString errorText() const;

    // The Mattermost user on the active server; "" when logged out.
    void setUserId(const QString &userId);
    Q_INVOKABLE void check();
    // Forgets what Nextcloud said (another login, or none).
    void forget();
    // Takes back the Away and the Vacation set here (turned off).
    void release();

signals:
    void stateChanged();
    void errorTextChanged();
    // The check is over, whatever the result.
    void finished();

private:
    bool needsFetch() const;
    void fetchHours(const QString &token, int check);
    void onHours(const NextcloudReply &reply, const QString &token, int check);
    void fetchAbsence(const QString &token, int check);
    void onAbsence(const NextcloudReply &reply);
    void fetchFailed(const NextcloudReply &reply);
    void apply();
    QString currentState(const QDateTime &now) const;
    QString offPeriod(const QDateTime &now) const;
    void applyPresence(const QString &offPeriod);
    void onPresence(const ApiResponse &response, const QString &offPeriod);
    void putPresence(const QString &status, std::function<void()> done);
    void finish();
    QVariant stored(const QString &key) const;
    void store(const QString &key, const QVariant &value);
    void setState(const QString &state);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    NextcloudClient *m_client;
    NextcloudAccount *m_account;
    CustomStatus *m_customStatus;
    WorkingHours m_hours;
    QDateTime m_absenceStart; // invalid: not absent
    QDateTime m_absenceEnd;
    QDateTime m_fetched; // invalid: nothing known yet
    QString m_userId;
    QString m_state;
    QString m_errorText;
    int m_check = 0; // replies to an earlier check are ignored
    bool m_checking = false;
};

#endif // FJORDTALK_NEXTCLOUDSTATUS_H
