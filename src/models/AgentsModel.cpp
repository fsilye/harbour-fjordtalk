// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "AgentsModel.h"
#include "core/ServerUrl.h"
#include "network/ApiClient.h"

#include <algorithm>

namespace {

const QString PreferencesPath = QStringLiteral("/api/v4/users/me/preferences");
const QString Category = QStringLiteral("agents");
const QString Name = QStringLiteral("selected_agent");
const int NotFound = 404; // no agents on the server, or nothing chosen yet

QJsonArray preference(const QString &userId, const QString &agentId)
{
    return {QJsonObject{{QStringLiteral("user_id"), userId},
                        {QStringLiteral("category"), Category},
                        {QStringLiteral("name"), Name},
                        {QStringLiteral("value"), agentId}}};
}

bool lackLlm(const QVector<Agent> &agents)
{
    return std::any_of(agents.cbegin(), agents.cend(),
                       [](const Agent &agent) { return agent.llm().isEmpty(); });
}

// /api/v4/agents has been both a list and an object with one.
QJsonArray agentList(const QJsonDocument &json)
{
    return json.isArray() ? json.array()
                          : json.object().value(QStringLiteral("agents")).toArray();
}

} // namespace

AgentsModel::AgentsModel(ApiClient *api, QObject *parent)
    : QAbstractListModel(parent)
    , m_api(api)
{
}

int AgentsModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_agents.size();
}

QVariant AgentsModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_agents.size())
        return QVariant();
    const Agent &agent = m_agents.at(index.row());
    switch (role) {
    case IdRole: return agent.id;
    case NameRole: return agent.name;
    case LlmRole: return agent.llm();
    case AvatarUrlRole: return avatarUrl(agent);
    case ChosenRole: return index.row() == m_chosen;
    default: return QVariant();
    }
}

QHash<int, QByteArray> AgentsModel::roleNames() const
{
    return {
        {IdRole, "agentId"},
        {NameRole, "name"},
        {LlmRole, "llm"},
        {AvatarUrlRole, "avatarUrl"},
        {ChosenRole, "chosen"},
    };
}

const QVector<Agent> &AgentsModel::agents() const
{
    return m_agents;
}

QString AgentsModel::avatarUrl(const Agent &agent) const
{
    if (agent.pictureUpdate <= 0)
        return QString();
    const QString path = QStringLiteral("/api/v4/users/%1/image?_=%2")
                             .arg(agent.id)
                             .arg(agent.pictureUpdate);
    return ServerUrl::endpoint(m_api->server(), path).toString();
}

Agent AgentsModel::chosen() const
{
    return m_agents.value(m_chosen);
}

QString AgentsModel::chosenName() const
{
    return chosen().name;
}

QString AgentsModel::chosenLlm() const
{
    return chosen().llm();
}

QString AgentsModel::chosenId() const
{
    return chosen().id;
}

QString AgentsModel::chosenUsername() const
{
    return chosen().username;
}

bool AgentsModel::isAgentChat(const QString &channelId) const
{
    return !channelId.isEmpty()
           && (m_channels.contains(channelId)
               || std::any_of(m_agents.cbegin(), m_agents.cend(), [&channelId](const Agent &agent) {
                      return agent.channelId == channelId;
                  }));
}

void AgentsModel::rememberChannel(const QString &agentId, const QString &channelId)
{
    m_channels.insert(channelId, agentId);
}

void AgentsModel::setUserId(const QString &userId)
{
    ++m_generation;
    m_userId = userId;
    m_savedId.clear();
    m_channels.clear();
    m_loading = false;
    show(QVector<Agent>());
}

void AgentsModel::ask(const QString &path, Step next)
{
    const int generation = m_generation;
    m_api->get(path, [this, generation, next](const ApiResponse &response) {
        if (generation == m_generation)
            next(response);
    });
}

void AgentsModel::load()
{
    if (m_loading || m_userId.isEmpty())
        return;
    m_loading = true;
    ask(Agents::PluginPath + QStringLiteral("/ai_bots"),
        [this](const ApiResponse &response) { onAgents(response); });
}

void AgentsModel::onAgents(const ApiResponse &response)
{
    const QVector<Agent> agents = Agent::listFromJson(response.json.object());
    if (agents.isEmpty()) {
        m_loading = false;
        if (response.ok() || response.status == NotFound)
            show(agents);
        return;
    }
    ask(Agents::PluginPath + QStringLiteral("/agents"),
        [this, agents](const ApiResponse &models) {
            QVector<Agent> known = agents;
            Agents::readModels(&known, models.json.array());
            askDefaults(known);
        });
}

// An agent without a model uses its service's. Only those who manage agents
// may see the services.
void AgentsModel::askDefaults(const QVector<Agent> &agents)
{
    if (!lackLlm(agents)) {
        askChoice(agents);
        return;
    }
    ask(Agents::PluginPath + QStringLiteral("/services"),
        [this, agents](const ApiResponse &response) {
            QVector<Agent> known = agents;
            Agents::readDefaults(&known, response.json.array());
            askServices(known);
        });
}

// Everyone may see who runs an agent's model.
void AgentsModel::askServices(const QVector<Agent> &agents)
{
    if (!lackLlm(agents)) {
        askChoice(agents);
        return;
    }
    ask(QStringLiteral("/api/v4/agents"), [this, agents](const ApiResponse &response) {
        QVector<Agent> known = agents;
        Agents::readServices(&known, agentList(response.json));
        askChoice(known);
    });
}

void AgentsModel::askChoice(const QVector<Agent> &agents)
{
    const int choices = m_choices;
    const QString path = QStringLiteral("%1/%2/name/%3").arg(PreferencesPath, Category, Name);
    ask(path, [this, agents, choices](const ApiResponse &response) {
        m_loading = false;
        if (choices == m_choices && (response.ok() || response.status == NotFound))
            m_savedId = response.json.object().value(QStringLiteral("value")).toString();
        show(agents);
    });
}

void AgentsModel::show(const QVector<Agent> &agents)
{
    if (agents != m_agents) {
        beginResetModel();
        m_agents = agents;
        m_chosen = Agents::choose(agents, m_savedId);
        endResetModel();
        emit countChanged();
        emit chosenChanged();
        return;
    }
    setChosen(Agents::choose(m_agents, m_savedId));
}

void AgentsModel::setChosen(int row)
{
    if (row == m_chosen)
        return;
    m_chosen = row;
    emit dataChanged(index(0), index(m_agents.size() - 1), {ChosenRole});
    emit chosenChanged();
}

// The choice counts here also when it cannot be saved.
void AgentsModel::choose(const QString &agentId)
{
    if (agentId.isEmpty() || agentId == chosen().id)
        return;
    ++m_choices;
    m_savedId = agentId;
    setChosen(Agents::choose(m_agents, agentId));
    const int generation = m_generation;
    m_api->put(PreferencesPath, preference(m_userId, agentId),
               [this, generation](const ApiResponse &response) {
                   if (generation == m_generation && !response.ok())
                       emit failed(tr("Could not save the choice: %1").arg(response.error.message));
               });
}
