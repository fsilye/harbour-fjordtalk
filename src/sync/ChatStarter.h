// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CHATSTARTER_H
#define FJORDTALK_CHATSTARTER_H

#include <QJsonObject>
#include <QObject>
#include <QStringList>

class ApiClient;
class UserDirectory;
struct ApiResponse;

// Opens the direct message with one person (POST /api/v4/channels/direct)
// or the group message with several (POST /api/v4/channels/group); the
// server gives the existing one when there is one already. Then it is shown
// in the user's chat lists on all their devices (the preferences
// direct_channel_show and group_channel_show, as Mattermost's apps do).
// One request at a time. QML: "chatStarter".
class ChatStarter : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    ChatStarter(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    bool busy() const;
    void setUserId(const QString &userId);

    // userIds: the other people, without the user.
    Q_INVOKABLE void start(const QStringList &userIds);

public slots:
    // The answer still to come is ignored.
    void cancel();

signals:
    void busyChanged();
    // type: "D" or "G"; name: the other person's username, or the group's
    // names as the server gives them.
    void started(const QString &channelId, const QString &name, const QString &type);
    void failed(const QString &message);

private:
    void onChannel(const ApiResponse &response, const QStringList &userIds, int request);
    void showInLists(const QString &type, const QString &name);
    QString nameOf(const QJsonObject &channel, const QStringList &userIds) const;
    void setBusy(bool busy);

    ApiClient *m_api;
    UserDirectory *m_users;
    QString m_userId;
    int m_request = 0;
    bool m_busy = false;
};

#endif // FJORDTALK_CHATSTARTER_H
