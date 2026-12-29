// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_TYPINGWATCHER_H
#define FJORDTALK_TYPINGWATCHER_H

#include "network/EventStream.h"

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
// the same connection (draftEvent, for DraftSync), and so do new, edited and
// deleted messages (postEvent, for PostsModel), messages only the user
// sees ("ephemeral"), reactions added or taken away (reactionEvent) and
// the interactive dialogs integrations open (dialogRequested, for
// Integrations) and Mattermost Calls' events (callsEvent, for CallsWatcher). connected() tells that something may have been missed,
// see EventStream.
// QML: "typingWatcher".
class TypingWatcher : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString typingText READ typingText NOTIFY typingChanged)

public:
    static constexpr int TypingSeconds = 6;
    static constexpr int SendEverySeconds = 3;

    TypingWatcher(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    QString typingText() const;
    void setUserId(const QString &userId);

    // Returns a ticket for leave().
    Q_INVOKABLE int watch(const QString &channelId);
    // Stops, unless another chat has been opened since: its page may be
    // there before the old one is gone.
    Q_INVOKABLE void leave(int ticket);
    Q_INVOKABLE void stop();
    // The app is in front again: connects anew, as a connection rarely
    // survives the phone's sleep.
    Q_INVOKABLE void wake();
    // The user is typing in the watched chat (parentId: the thread, or empty).
    Q_INVOKABLE void sendTyping(const QString &parentId);

signals:
    void typingChanged();
    void draftEvent(const QJsonObject &draft, bool deleted);
    void postEvent(const QString &event, const QJsonObject &post);
    // reaction_added or reaction_removed in the watched chat: the reaction
    // object ({ user_id, post_id, emoji_name, create_at }).
    void reactionEvent(bool added, const QJsonObject &reaction);
    // The open_dialog event's OpenDialogRequest.
    void dialogRequested(const QJsonObject &request);
    // An AI agent's answer is being written, see AgentAnswers.
    void agentEvent(const QJsonObject &data);
    // An event of the Calls plugin ("custom_com.mattermost.calls...").
    void callsEvent(const QString &event, const QJsonObject &data, const QJsonObject &broadcast);
    void connected();

private:
    void onEvent(const QString &event, const QJsonObject &data, const QJsonObject &broadcast);
    void passOnPost(const QString &event, const QJsonObject &post);
    void passOnDraft(const QString &event, const QJsonObject &data);
    void someoneTyping(const QString &userId);
    void stopShowing(const QString &userId);
    void expire();

    ApiClient *m_api;
    UserDirectory *m_users;
    EventStream m_stream;
    QTimer m_expire;
    QHash<QString, qint64> m_typing; // user id -> when it stops showing (ms)
    QString m_channelId;
    QString m_userId;
    qint64 m_lastSent = 0;
    int m_ticket = 0;
};

#endif // FJORDTALK_TYPINGWATCHER_H
