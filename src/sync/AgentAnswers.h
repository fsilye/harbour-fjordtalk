// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// Follows Mattermost Mobile (app/products/agents/store/streaming_store.ts,
// actions/websocket/index.ts, actions/remote/generation_controls.ts and
// turn_content.ts, Copyright (c) 2015-present Mattermost, Inc., Apache-2.0).

#ifndef FJORDTALK_AGENTANSWERS_H
#define FJORDTALK_AGENTANSWERS_H

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QTimer>

class ApiClient;
struct ApiResponse;

// What AI agents are writing right now. An answer is an empty message at
// first; its text comes over the live connection of the open chat
// (TypingWatcher::agentEvent) and is in the message itself only when the
// answer is finished. Until then show() gives the text so far. It also tells
// that the agent is thinking, or waits for the user, which FjordTalk cannot
// answer yet. loopIn() brings an agent into a thread it was not mentioned in.
// QML: "agentAnswers".
class AgentAnswers : public QObject
{
    Q_OBJECT
    // Counts up with every change, for bindings with the functions below.
    Q_PROPERTY(int revision READ revision NOTIFY changed)

public:
    static constexpr int RefreshMs = 120;
    // Without a word from the server an answer is taken as finished.
    static constexpr int SilenceSeconds = 300;
    static constexpr int SilenceAfterReconnectSeconds = 20;

    explicit AgentAnswers(ApiClient *api, QObject *parent = nullptr);

    int revision() const;

    // The answer as Qt StyledText; html is that of the message itself.
    Q_INVOKABLE QString show(const QString &postId, const QString &html) const;
    Q_INVOKABLE bool isBusy(const QString &postId) const;
    Q_INVOKABLE bool isWaiting(const QString &postId) const;
    Q_INVOKABLE void stop(const QString &postId);
    // The same answer anew, in place of the old one.
    Q_INVOKABLE void regenerate(const QString &postId);
    // The agent answers the user's reply after all, see AgentReminder.
    Q_INVOKABLE void loopIn(const QString &replyId, const QString &agentUsername);
    // "", "busy", "done" or "failed".
    Q_INVOKABLE QString loopInState(const QString &replyId) const;

    // Asks whether an answer that came earlier waits for the user.
    void check(const QString &postId, const QString &conversationId);

public slots:
    void clear();
    // The data of a "postupdate" event.
    void takeEvent(const QJsonObject &data);
    // As PostsModel::takeEvent().
    void takePost(const QString &event, const QJsonObject &post);
    // Something may have been missed.
    void reconnected();

signals:
    void changed();
    void failed(const QString &message);

private:
    enum Phase { Thinking, UsingTool, ReadingSkill, Writing, Waiting };

    struct Answer
    {
        Phase phase = Thinking;
        QString text;    // Markdown, so far
        QString html;    // of the text
        bool stopped = false; // by the user; the rest is ignored
        bool heard = false;   // since it was asked for
        qint64 until = 0;     // ms; see SilenceSeconds
    };

    void begin(const QString &postId);
    void finish(const QString &postId);
    void forget(const QString &postId);
    void takeContent(const QString &postId, const QJsonObject &data);
    void takeTools(Answer *answer, const QString &json);
    void onRegenerated(const QString &postId, const ApiResponse &response);
    void onConversation(const QString &postId, const QJsonObject &conversation);
    void onLoopedIn(const QString &replyId, const ApiResponse &response);
    void expire();
    void update();

    ApiClient *m_api;
    QHash<QString, Answer> m_answers; // by post id
    QHash<QString, QString> m_loopIns; // loopInState() by reply id
    QTimer m_refresh; // many words come in a second
    QTimer m_expire;
    int m_revision = 0;
    int m_generation = 0; // answers for an earlier user are ignored
};

#endif // FJORDTALK_AGENTANSWERS_H
