// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_TYPINGWATCHER_H
#define FJORDTALK_TYPINGWATCHER_H

#include "network/WebSocketClient.h"

#include <QDateTime>
#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QTimer>

class ApiClient;
class UserDirectory;

// "kari is typing..." for the chat on screen, both ways. Mattermost sends
// typing only over its WebSocket event stream (/api/v4/websocket), so
// while a chat is open (watch()) this keeps a connection to the active
// server, and only then: it is closed with stop(). Others are shown for
// TypingSeconds after their last "typing" event, or until their post
// arrives; sendTyping() sends the user's "user_typing", at most every
// SendEverySeconds. The drafts the user writes on other devices come over
// the same connection (draftEvent, for DraftSync). A dropped connection is opened again after a moment.
// QML: "typingWatcher".
class TypingWatcher : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString typingText READ typingText NOTIFY typingChanged)

public:
    static constexpr int TypingSeconds = 6;
    static constexpr int SendEverySeconds = 3;
    static constexpr int RetrySeconds = 5;
    static constexpr int PingSeconds = 30;

    TypingWatcher(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);
    ~TypingWatcher() override;

    QString typingText() const;
    void setUserId(const QString &userId);

    Q_INVOKABLE void watch(const QString &channelId);
    Q_INVOKABLE void stop();
    // The user is typing in the watched chat (parentId: the thread, or empty).
    Q_INVOKABLE void sendTyping(const QString &parentId);

signals:
    void typingChanged();
    void draftEvent(const QJsonObject &draft, bool deleted);

private:
    void connectNow();
    void onClosed();
    void onText(const QString &text);
    void passOnDraft(const QString &event, const QJsonObject &data);
    void someoneTyping(const QString &userId);
    void stopShowing(const QString &userId);
    void expire();

    ApiClient *m_api;
    UserDirectory *m_users;
    WebSocketClient m_socket;
    QTimer m_retry;
    QTimer m_ping;
    QTimer m_expire;
    QHash<QString, qint64> m_typing; // user id -> when it stops showing (ms)
    QString m_channelId;
    QString m_userId;
    qint64 m_lastSent = 0;
    int m_seq = 0;
};

#endif // FJORDTALK_TYPINGWATCHER_H
