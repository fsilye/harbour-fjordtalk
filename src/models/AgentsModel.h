// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// Follows Mattermost Mobile (app/products/agents/actions/remote/bots.ts and
// preference.ts, Copyright (c) 2015-present Mattermost, Inc., Apache-2.0).

#ifndef FJORDTALK_AGENTSMODEL_H
#define FJORDTALK_AGENTSMODEL_H

#include "core/Agent.h"

#include <QAbstractListModel>

#include <functional>

class ApiClient;
struct ApiResponse;

// The AI agents of the active server that the user may use, with the language
// model (LLM) of each where the server tells it; empty when the server has no
// agents. One is the chosen one. The choice is a preference on the server, so
// it is the same in Mattermost's own apps.
// QML: "agentsModel".
class AgentsModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(QString chosenName READ chosenName NOTIFY chosenChanged)
    Q_PROPERTY(QString chosenLlm READ chosenLlm NOTIFY chosenChanged)
    Q_PROPERTY(QString chosenId READ chosenId NOTIFY chosenChanged)
    Q_PROPERTY(QString chosenUsername READ chosenUsername NOTIFY chosenChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        NameRole,
        LlmRole,
        AvatarUrlRole,
        ChosenRole,
    };

    explicit AgentsModel(ApiClient *api, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Without an id when there are no agents.
    Agent chosen() const;
    QString chosenName() const;
    QString chosenLlm() const;
    QString chosenId() const;
    QString chosenUsername() const;

    // Another user or server: forgets everything.
    void setUserId(const QString &userId);

    // Asks the server; without an answer they stay as they were.
    Q_INVOKABLE void load();
    Q_INVOKABLE void choose(const QString &agentId);
    const QVector<Agent> &agents() const;
    // Its picture, or empty when it has none of its own.
    QString avatarUrl(const Agent &agent) const;
    // The direct chat with one of the agents.
    Q_INVOKABLE bool isAgentChat(const QString &channelId) const;
    // The server made the direct chat with an agent.
    void rememberChannel(const QString &agentId, const QString &channelId);

signals:
    void countChanged();
    void chosenChanged();
    void failed(const QString &message);

private:
    using Step = std::function<void(const ApiResponse &)>;

    // The answer is left out when the user has changed meanwhile.
    void ask(const QString &path, Step next);
    void onAgents(const ApiResponse &response);
    void askDefaults(const QVector<Agent> &agents);
    void askServices(const QVector<Agent> &agents);
    void askChoice(const QVector<Agent> &agents);
    void show(const QVector<Agent> &agents);
    void setChosen(int row);

    ApiClient *m_api;
    QString m_userId;
    QString m_savedId; // what the preference says
    QVector<Agent> m_agents;
    QHash<QString, QString> m_channels; // agent id by channel, made meanwhile
    int m_chosen = -1;
    int m_generation = 0; // answers for an earlier user are ignored
    int m_choices = 0;    // a preference older than a choice is ignored
    bool m_loading = false;
};

#endif // FJORDTALK_AGENTSMODEL_H
