// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Agent.h"

#include <QHash>

#include <algorithm>
#include <functional>

namespace {

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

QString serviceName(const QString &type)
{
    static const QHash<QString, QString> names{
        {QStringLiteral("openai"), QStringLiteral("OpenAI")},
        {QStringLiteral("openaicompatible"), QStringLiteral("OpenAI-compatible")},
        {QStringLiteral("azure"), QStringLiteral("Azure OpenAI")},
        {QStringLiteral("anthropic"), QStringLiteral("Anthropic")},
        {QStringLiteral("bedrock"), QStringLiteral("Amazon Bedrock")},
        {QStringLiteral("cohere"), QStringLiteral("Cohere")},
        {QStringLiteral("mistral"), QStringLiteral("Mistral")},
        {QStringLiteral("gemini"), QStringLiteral("Google Gemini")},
        {QStringLiteral("vertex"), QStringLiteral("Google Vertex AI")},
    };
    return names.value(type, type);
}

Agent fromJson(const QJsonObject &object)
{
    Agent agent;
    agent.id = text(object, "id");
    agent.username = text(object, "username");
    agent.name = text(object, "displayName");
    if (agent.name.isEmpty())
        agent.name = agent.username;
    agent.channelId = text(object, "dmChannelID");
    agent.pictureUpdate =
        static_cast<qint64>(object.value(QStringLiteral("lastIconUpdate")).toDouble());
    agent.standard = object.value(QStringLiteral("isDefault")).toBool()
                     || object.value(QStringLiteral("is_default")).toBool();
    return agent;
}

// By the value of one of their keys.
QHash<QString, QJsonObject> indexed(const QJsonArray &list, const char *key)
{
    QHash<QString, QJsonObject> objects;
    for (const QJsonValue &value : list)
        objects.insert(text(value.toObject(), key), value.toObject());
    return objects;
}

} // namespace

bool Agent::operator==(const Agent &other) const
{
    return id == other.id && name == other.name && username == other.username
           && channelId == other.channelId && serviceId == other.serviceId && model == other.model
           && service == other.service && pictureUpdate == other.pictureUpdate
           && standard == other.standard;
}

QVector<Agent> Agent::listFromJson(const QJsonObject &object)
{
    QVector<Agent> agents;
    for (const QJsonValue &value : object.value(QStringLiteral("bots")).toArray()) {
        const Agent agent = fromJson(value.toObject());
        if (!agent.id.isEmpty())
            agents.append(agent);
    }
    return agents;
}

// An agent's configuration has an id of its own; the name is the bot's.
void Agents::readModels(QVector<Agent> *agents, const QJsonArray &configs)
{
    const QHash<QString, QJsonObject> byName = indexed(configs, "name");
    for (Agent &agent : *agents) {
        const QJsonObject config = byName.value(agent.username);
        agent.model = text(config, "model");
        agent.serviceId = text(config, "serviceID");
    }
}

void Agents::readDefaults(QVector<Agent> *agents, const QJsonArray &services)
{
    const QHash<QString, QJsonObject> byId = indexed(services, "id");
    for (Agent &agent : *agents) {
        if (agent.model.isEmpty() && !agent.serviceId.isEmpty())
            agent.model = text(byId.value(agent.serviceId), "defaultModel");
    }
}

void Agents::readServices(QVector<Agent> *agents, const QJsonArray &list)
{
    const QHash<QString, QJsonObject> byName = indexed(list, "username");
    for (Agent &agent : *agents)
        agent.service = serviceName(text(byName.value(agent.username), "service_type"));
}

int Agents::choose(const QVector<Agent> &agents, const QString &savedId)
{
    const auto position = [&agents](const std::function<bool(const Agent &)> &matches) {
        const auto it = std::find_if(agents.cbegin(), agents.cend(), matches);
        return it == agents.cend() ? -1 : static_cast<int>(it - agents.cbegin());
    };
    const int saved = position([&savedId](const Agent &agent) { return agent.id == savedId; });
    if (saved >= 0)
        return saved;
    const int standard = position([](const Agent &agent) { return agent.standard; });
    return standard >= 0 || agents.isEmpty() ? standard : 0;
}
