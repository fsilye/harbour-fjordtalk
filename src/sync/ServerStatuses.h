// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_SERVERSTATUSES_H
#define FJORDTALK_SERVERSTATUSES_H

#include "network/AccountClients.h"

#include <QDateTime>
#include <QHash>
#include <QObject>

class AccountsModel;
class ApiClient;
class AutoAway;
class CustomStatus;

// Sets what comes from Nextcloud (NextcloudStatus, MeetingStatus) on every
// Mattermost server the user is logged in to. Each server saves it and tells
// all the user's Mattermost apps: web, desktop and mobile.
//
// The active server's custom status is set through the shared CustomStatus,
// so About me follows; the other servers have one of their own.
// QML: "serverStatuses".
class ServerStatuses : public QObject
{
    Q_OBJECT
    // The names of the servers, for Settings.
    Q_PROPERTY(QString serverNames READ serverNames NOTIFY serversChanged)
    // One line per server that did not take a status.
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)

public:
    ServerStatuses(AccountsModel *accounts, ApiClient *activeApi, CustomStatus *activeStatus,
                   QObject *parent = nullptr);

    bool hasServers() const;
    // Requests are under way; settled() follows.
    bool busy() const;
    QString serverNames() const;
    QString errorText() const;

    // offPeriod names the time off that now belongs to; "" when it is none.
    // absent: it is an absence, not just outside working hours.
    void applyTimeOff(const QString &offPeriod, bool absent);
    // until: the end of the meeting; invalid when there is none.
    void applyMeeting(const QDateTime &until);

signals:
    void serversChanged();
    void errorTextChanged();
    void settled();

private:
    CustomStatus *customStatusFor(const Account &account);
    AutoAway *autoAwayFor(const Account &account);
    QStringList errorsOf(const Account &account) const;
    void onBusyChanged();
    void updateErrorText();

    AccountsModel *m_accounts;
    ApiClient *m_activeApi;
    CustomStatus *m_activeStatus;
    AccountClients m_clients;
    QHash<QString, CustomStatus *> m_customStatuses; // by user id
    QHash<QString, AutoAway *> m_autoAways;          // by user id
    QString m_errorText;
};

#endif // FJORDTALK_SERVERSTATUSES_H
