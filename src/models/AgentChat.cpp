// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "AgentChat.h"
#include "AgentsModel.h"
#include "PostsModel.h"
#include "network/ApiClient.h"
#include "sync/AgentAnswers.h"

#include <QJsonArray>

namespace {

const QString DirectChannelPath = QStringLiteral("/api/v4/channels/direct");

} // namespace

AgentChat::AgentChat(ApiClient *api, AgentsModel *agents, PostsModel *posts,
                     AgentAnswers *answers, QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_agents(agents)
    , m_posts(posts)
    , m_answers(answers)
{
    connect(agents, &AgentsModel::chosenChanged, this, &AgentChat::follow);
    connect(posts, &PostsModel::countChanged, this, &AgentChat::lookAtLatest);
    connect(posts, &PostsModel::dataChanged, this, &AgentChat::lookAtLatest);
    connect(posts, &PostsModel::threadStarted, this,
            [this](const QString &rootId) { m_roots.insert(m_agentId, rootId); });
    connect(posts, &PostsModel::removed, this, [this](const QString &postId) {
        if (postId == m_roots.value(m_agentId))
            startAfresh();
    });
}

QString AgentChat::channelId() const
{
    return m_channelId;
}

QString AgentChat::errorText() const
{
    return m_errorText;
}

QString AgentChat::answerId() const
{
    return m_answerId;
}

bool AgentChat::regenerable() const
{
    return m_regenerable;
}

void AgentChat::setUserId(const QString &userId)
{
    leave();
    m_userId = userId;
    m_draft.clear();
    emit draftChanged();
    m_channels.clear();
    m_roots.clear();
}

int AgentChat::open()
{
    m_open = true;
    follow();
    return ++m_ticket;
}

void AgentChat::close(int ticket)
{
    if (ticket == m_ticket)
        leave();
}

void AgentChat::leave()
{
    m_open = false;
    m_agentId.clear();
    setChannelId(QString());
    setErrorText(QString());
    m_posts->clear();
}

// The list of agents is also loaded anew while the chat is open.
void AgentChat::follow()
{
    const Agent agent = m_agents->chosen();
    if (!m_open || agent.id.isEmpty() || (agent.id == m_agentId && !m_channelId.isEmpty()))
        return;
    m_agentId = agent.id;
    setErrorText(QString());
    const QString known = m_channels.value(agent.id, agent.channelId);
    if (!known.isEmpty()) {
        enter(known);
        return;
    }
    setChannelId(QString());
    m_posts->clear();
    askForChannel(agent.id);
}

// The server makes the direct chat when there is none yet.
void AgentChat::askForChannel(const QString &agentId)
{
    const QString userId = m_userId;
    m_api->post(DirectChannelPath, QJsonArray{userId, agentId},
                [this, agentId, userId](const ApiResponse &response) {
                    if (userId == m_userId)
                        onChannel(agentId, response);
                });
}

void AgentChat::onChannel(const QString &agentId, const ApiResponse &response)
{
    const QString channelId = response.json.object().value(QStringLiteral("id")).toString();
    if (response.ok() && !channelId.isEmpty()) {
        m_channels.insert(agentId, channelId);
        m_agents->rememberChannel(agentId, channelId);
    }
    if (!m_open || agentId != m_agentId || !m_channelId.isEmpty())
        return;
    if (m_channels.contains(agentId))
        enter(channelId);
    else
        setErrorText(tr("Could not open the chat: %1").arg(response.error.message));
}

void AgentChat::enter(const QString &channelId)
{
    const QString rootId = m_roots.value(m_agentId);
    if (rootId.isEmpty())
        m_posts->startThread(channelId);
    else
        m_posts->loadThread(channelId, rootId);
    setChannelId(channelId);
}

void AgentChat::startAfresh()
{
    m_roots.remove(m_agentId);
    if (!m_channelId.isEmpty())
        m_posts->startThread(m_channelId);
}

void AgentChat::showConversation(const QString &agentId, const QString &channelId,
                                 const QString &rootId)
{
    if (agentId.isEmpty() || channelId.isEmpty() || rootId.isEmpty())
        return;
    m_channels.insert(agentId, channelId);
    m_agents->rememberChannel(agentId, channelId);
    m_roots.insert(agentId, rootId);
    if (m_agents->chosenId() != agentId)
        m_agents->choose(agentId); // follow() shows it when open
    else if (m_open && m_agentId == agentId)
        enter(channelId);
}

void AgentChat::send(const QString &message)
{
    if (!m_channelId.isEmpty())
        m_posts->send(message, QStringList(), m_roots.value(m_agentId));
}

void AgentChat::lookAtLatest()
{
    const Post latest = m_posts->latest();
    const QString answerId = latest.agent ? latest.id : QString();
    if (answerId == m_answerId && latest.regenerable == m_regenerable)
        return;
    const bool another = answerId != m_answerId;
    m_answerId = answerId;
    m_regenerable = latest.regenerable;
    emit answerChanged();
    if (another)
        checkAnswer();
}

void AgentChat::checkAnswer()
{
    if (!m_answerId.isEmpty())
        m_answers->check(m_answerId, m_posts->latest().conversationId);
}

void AgentChat::setChannelId(const QString &channelId)
{
    if (m_channelId == channelId)
        return;
    m_channelId = channelId;
    emit channelIdChanged();
}

void AgentChat::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
