// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_SERVERSYNC_H
#define FJORDTALK_SERVERSYNC_H

#include "auth/Account.h"
#include "core/Channel.h"
#include "network/ApiClient.h"
#include "network/WebSocketClient.h"

#include <QDateTime>
#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QTimer>

// The live connection to one Mattermost server, for one logged-in account:
// Mattermost's WebSocket event stream (/api/v4/websocket), as the other
// Mattermost apps use it to stay in step.
//
// - It reconnects by itself (waiting longer after each failure, up to a
//   minute) and pings the server; a connection silent for too long is
//   replaced.
// - It keeps the unread and mention counts per channel: fetched from the
//   REST API when the connection opens (/users/me/teams, then per team the
//   channels and the user's channel members), then kept up to date from
//   the events: "posted" adds one (not for the user's own posts or the chat
//   on screen), "channel_viewed" - also from the user's other devices -
//   clears a channel.
// - Every event is passed on with eventReceived(type, data), "data" with
//   Mattermost's JSON strings (post, reaction) already parsed.
class ServerSync : public QObject
{
    Q_OBJECT

public:
    static constexpr int PingSeconds = 30;
    static constexpr int SilentSeconds = 75;
    static constexpr int MaxBackoffSeconds = 60;

    explicit ServerSync(const Account &account, QObject *parent = nullptr);
    ~ServerSync() override;

    const Account &account() const;
    bool connected() const;
    int unreadCount() const;
    int mentionCount() const;
    // Per channel or direct message (id -> count); missing means none.
    const QHash<QString, int> &unreadByChannel() const;
    const QHash<QString, int> &mentionsByChannel() const;

    void start();
    // The channel on screen: its new posts do not count as unread.
    void setViewingChannel(const QString &channelId);
    // Tells the others the user is typing in the channel (or thread).
    void sendTyping(const QString &channelId, const QString &parentId);

signals:
    void stateChanged();
    void countsChanged();
    void eventReceived(const QString &type, const QJsonObject &data);

private:
    void connectNow();
    void onOpened();
    void onClosed();
    void onText(const QString &text);
    void checkAlive();
    void refreshCounts();
    void countTeam(const QString &teamId, int generation);
    void countMembers(const QString &teamId, const QVector<Channel> &channels, int generation);
    void onPosted(const QJsonObject &data, const QJsonObject &post);
    void clearChannel(const QString &channelId);
    void beginCount();
    void endCount();

    Account m_account;
    WebSocketClient m_socket;
    ApiClient m_api;
    QTimer m_reconnect;
    QTimer m_watchdog;
    QDateTime m_lastActivity;
    QHash<QString, int> m_unread;   // channel id -> unread messages
    QHash<QString, int> m_mentions; // channel id -> unread mentions
    QHash<QString, int> m_newUnread;   // being counted by refreshCounts()
    QHash<QString, int> m_newMentions;
    QString m_viewing;
    int m_backoffSeconds = 1;
    int m_seq = 0; // numbers the actions sent over the socket
    int m_countGeneration = 0;
    int m_pendingCounts = 0;
    bool m_connected = false;
};

#endif // FJORDTALK_SERVERSYNC_H
