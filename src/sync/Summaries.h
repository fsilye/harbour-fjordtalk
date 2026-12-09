// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// Follows Mattermost Mobile (app/products/agents/actions/remote/
// channel_summary.ts and components/channel_summary_sheet, Copyright (c)
// 2015-present Mattermost, Inc., Apache-2.0) and the API of Mattermost Agents
// (mattermost-plugin-agents, api/api_channel.go and api/api_post.go,
// Apache-2.0).

#ifndef FJORDTALK_SUMMARIES_H
#define FJORDTALK_SUMMARIES_H

#include <QDateTime>
#include <QJsonObject>
#include <QObject>

class AgentsModel;
class ApiClient;
struct ApiResponse;

// Asks the chosen agent (AgentsModel) to sum up a channel or a thread. The
// agent writes the summary in the direct chat with the user, as a new
// conversation; started() tells where, so that it can be opened (AgentChat::
// showConversation). Needs Mattermost Professional or higher on the server.
// QML: "summaries".
class Summaries : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    // The server sums up at most this many days.
    static constexpr int MaxDays = 14;

    Summaries(ApiClient *api, AgentsModel *agents, QObject *parent = nullptr);

    bool busy() const;

    // The prompt is the user's own instruction; it may be empty. sinceMs is
    // when the user last read the channel, 0 when not known.
    Q_INVOKABLE void summarizeUnread(const QString &channelId, const QString &teamId,
                                     qint64 sinceMs, const QString &prompt);
    Q_INVOKABLE void summarizeDays(const QString &channelId, const QString &teamId, int days,
                                   const QString &prompt);
    // Whole days, from the start of the first to the end of the last.
    Q_INVOKABLE void summarizeRange(const QString &channelId, const QString &teamId,
                                    const QDateTime &first, const QDateTime &last,
                                    const QString &prompt);
    // The days from first to last, both included.
    Q_INVOKABLE int daysIn(const QDateTime &first, const QDateTime &last) const;
    // A message of the thread, or its first one.
    Q_INVOKABLE void summarizeThread(const QString &postId);

public slots:
    // Another user or server: answers still to come are ignored.
    void clear();

signals:
    void busyChanged();
    // The summary is being written: postId is its message in channelId.
    void started(const QString &agentId, const QString &channelId, const QString &postId);
    void failed(const QString &message);

private:
    void summarizeChannel(const QString &channelId, const QString &teamId, QJsonObject body,
                          const QString &prompt);
    void ask(const QString &path, const QJsonObject &body);
    void onAnswer(const QString &agentId, const ApiResponse &response);
    void setBusy(bool busy);

    ApiClient *m_api;
    AgentsModel *m_agents;
    int m_generation = 0;
    bool m_busy = false;
};

#endif // FJORDTALK_SUMMARIES_H
