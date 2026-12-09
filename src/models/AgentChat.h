// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// Follows Mattermost Mobile (app/products/agents/screens/agent_chat/
// agent_chat.tsx, Copyright (c) 2015-present Mattermost, Inc., Apache-2.0).

#ifndef FJORDTALK_AGENTCHAT_H
#define FJORDTALK_AGENTCHAT_H

#include <QHash>
#include <QObject>
#include <QString>

class AgentAnswers;
class AgentsModel;
class ApiClient;
class PostsModel;
struct ApiResponse;

// The conversation with the chosen agent (AgentsModel). On the server it is a
// thread in the direct chat with the agent: the first message starts it, and
// the agent knows what was said in it. Each agent has its own, which is there
// until startAfresh() or until the app is closed. The messages are in a
// PostsModel of its own (QML: "agentPosts").
// QML: "agentChat".
class AgentChat : public QObject
{
    Q_OBJECT
    // Empty until the server has told; nothing can be sent before that.
    Q_PROPERTY(QString channelId READ channelId NOTIFY channelIdChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    // The newest message when it is an agent's answer, else empty.
    Q_PROPERTY(QString answerId READ answerId NOTIFY answerChanged)
    Q_PROPERTY(bool regenerable READ regenerable NOTIFY answerChanged)
    // What is written but not sent, kept while the page is closed.
    Q_PROPERTY(QString draft MEMBER m_draft NOTIFY draftChanged)

public:
    AgentChat(ApiClient *api, AgentsModel *agents, PostsModel *posts, AgentAnswers *answers,
              QObject *parent = nullptr);

    QString channelId() const;
    QString errorText() const;
    QString answerId() const;
    bool regenerable() const;

    // Another user or server: forgets everything.
    void setUserId(const QString &userId);

    // From open() to close() the chosen agent is followed. Returns a ticket
    // for close(): the page of a later open() may be there already.
    Q_INVOKABLE int open();
    Q_INVOKABLE void close(int ticket);
    Q_INVOKABLE void startAfresh();
    // An agent's conversation that is already there, such as a summary
    // (Summaries): the agent becomes the chosen one, and its conversation
    // is the one that starts with rootId.
    Q_INVOKABLE void showConversation(const QString &agentId, const QString &channelId,
                                      const QString &rootId);
    Q_INVOKABLE void send(const QString &message);

public slots:
    // The answer may no longer wait for the user.
    void checkAnswer();

signals:
    void channelIdChanged();
    void errorTextChanged();
    void answerChanged();
    void draftChanged();

private:
    void leave();
    void follow();
    void askForChannel(const QString &agentId);
    void onChannel(const QString &agentId, const ApiResponse &response);
    void enter(const QString &channelId);
    void lookAtLatest();
    void setChannelId(const QString &channelId);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    AgentsModel *m_agents;
    PostsModel *m_posts;
    AgentAnswers *m_answers;
    QString m_userId;
    QString m_agentId; // whose conversation is shown
    QString m_channelId;
    QString m_errorText;
    QString m_answerId;
    QString m_draft;
    int m_ticket = 0;
    bool m_regenerable = false;
    bool m_open = false;
    QHash<QString, QString> m_channels; // by agent id
    QHash<QString, QString> m_roots;    // the conversation's first message, likewise
};

#endif // FJORDTALK_AGENTCHAT_H
