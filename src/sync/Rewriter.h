// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// Follows Mattermost Mobile (app/products/agents/hooks/use_rewrite.ts,
// client/rest.ts and screens/rewrite_options, Copyright (c) 2015-present
// Mattermost, Inc., Apache-2.0).

#ifndef FJORDTALK_REWRITER_H
#define FJORDTALK_REWRITER_H

#include <QObject>

class AgentsModel;
class ApiClient;
struct ApiResponse;

// Asks the chosen agent (AgentsModel) to rewrite a message being written,
// with the server's POST /api/v4/posts/rewrite. The new text comes in
// rewritten(); nothing is changed by itself. With an empty message the agent
// writes one from the instruction. One request at a time.
// QML: "rewriter".
class Rewriter : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    Rewriter(ApiClient *api, AgentsModel *agents, QObject *parent = nullptr);

    bool busy() const;

    // action: "shorten", "elaborate", "improve_writing", "fix_spelling",
    // "simplify", "summarize" or "custom" (with the instruction).
    Q_INVOKABLE void rewrite(const QString &message, const QString &action,
                             const QString &instruction = QString());

public slots:
    // The answer still to come is ignored; also for another user.
    void cancel();

signals:
    void busyChanged();
    void rewritten(const QString &text);
    void failed(const QString &message);

private:
    void onAnswer(const ApiResponse &response);
    void setBusy(bool busy);

    ApiClient *m_api;
    AgentsModel *m_agents;
    int m_generation = 0;
    bool m_busy = false;
};

#endif // FJORDTALK_REWRITER_H
