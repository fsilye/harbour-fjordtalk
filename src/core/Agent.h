// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// Follows Mattermost Mobile (app/products/agents/types, utils.ts and
// client/rest.ts, Copyright (c) 2015-present Mattermost, Inc., Apache-2.0).

#ifndef FJORDTALK_AGENT_H
#define FJORDTALK_AGENT_H

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QVector>

// One of the server's AI agents: a bot with a language model (LLM) that the
// administrator has chosen. Users choose the agent, never the model itself.
struct Agent
{
    QString id; // the bot's user id
    QString name;
    QString username;
    QString channelId; // the direct chat with it; empty when there is none yet
    QString serviceId;
    QString model;   // e.g. "gpt-5"; empty when the server does not tell
    QString service; // who runs the model, e.g. "Anthropic"; likewise
    qint64 pictureUpdate = 0; // 0: no picture of its own
    bool standard = false;    // the administrator's default

    // The model, or else the service.
    QString llm() const { return model.isEmpty() ? service : model; }
    bool operator==(const Agent &other) const;

    // The answer of /plugins/mattermost-ai/ai_bots.
    static QVector<Agent> listFromJson(const QJsonObject &object);
};

namespace Agents {

const QString PluginPath = QStringLiteral("/plugins/mattermost-ai");

// Fill in what ai_bots does not have, from the answers of
void readModels(QVector<Agent> *agents, const QJsonArray &configs);    // the plugin's /agents
void readDefaults(QVector<Agent> *agents, const QJsonArray &services); // its /services
void readServices(QVector<Agent> *agents, const QJsonArray &list);     // /api/v4/agents

// The one the user chose before, else the default, else the first; -1
// without agents.
int choose(const QVector<Agent> &agents, const QString &savedId);

} // namespace Agents

#endif // FJORDTALK_AGENT_H
