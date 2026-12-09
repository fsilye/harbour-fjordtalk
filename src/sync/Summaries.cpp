// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Summaries.h"
#include "core/Agent.h"
#include "models/AgentsModel.h"
#include "network/ApiClient.h"

#include <QUrl>

namespace {

const QString ChannelSummary = QStringLiteral("summarize_channel");
const QString ThreadSummary = QStringLiteral("summarize_thread");

QString inUtc(const QDate &date, const QTime &time)
{
    return QDateTime(date, time, Qt::UTC).toString(Qt::ISODate);
}

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

} // namespace

Summaries::Summaries(ApiClient *api, AgentsModel *agents, QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_agents(agents)
{
}

bool Summaries::busy() const
{
    return m_busy;
}

void Summaries::summarizeUnread(const QString &channelId, const QString &teamId, qint64 sinceMs,
                                const QString &prompt)
{
    QJsonObject body{{QStringLiteral("unreads_only"), true}};
    if (sinceMs > 0)
        body.insert(QStringLiteral("since"),
                    QDateTime::fromMSecsSinceEpoch(sinceMs, Qt::UTC).toString(Qt::ISODate));
    summarizeChannel(channelId, teamId, body, prompt);
}

void Summaries::summarizeDays(const QString &channelId, const QString &teamId, int days,
                              const QString &prompt)
{
    summarizeChannel(channelId, teamId, {{QStringLiteral("days"), qBound(1, days, MaxDays)}},
                     prompt);
}

// As Mattermost Mobile: whole days in UTC, so that nothing is left out.
void Summaries::summarizeRange(const QString &channelId, const QString &teamId,
                               const QDateTime &first, const QDateTime &last,
                               const QString &prompt)
{
    const int days = daysIn(first, last);
    if (days < 1 || days > MaxDays) {
        emit failed(tr("Choose at most %1 days.").arg(MaxDays));
        return;
    }
    const QJsonObject body{
        {QStringLiteral("since"), inUtc(first.toLocalTime().date(), QTime(0, 0))},
        {QStringLiteral("until"), inUtc(last.toLocalTime().date(), QTime(23, 59, 59))}};
    summarizeChannel(channelId, teamId, body, prompt);
}

int Summaries::daysIn(const QDateTime &first, const QDateTime &last) const
{
    return int(first.toLocalTime().date().daysTo(last.toLocalTime().date())) + 1;
}

void Summaries::summarizeChannel(const QString &channelId, const QString &teamId,
                                 QJsonObject body, const QString &prompt)
{
    body.insert(QStringLiteral("analysis_type"), ChannelSummary);
    if (!prompt.trimmed().isEmpty())
        body.insert(QStringLiteral("prompt"), prompt.trimmed());
    if (!teamId.isEmpty())
        body.insert(QStringLiteral("team_id"), teamId);
    ask(QStringLiteral("%1/channel/%2/analyze").arg(Agents::PluginPath, channelId), body);
}

void Summaries::summarizeThread(const QString &postId)
{
    ask(QStringLiteral("%1/post/%2/analyze").arg(Agents::PluginPath, postId),
        {{QStringLiteral("analysis_type"), ThreadSummary}});
}

void Summaries::ask(const QString &path, const QJsonObject &body)
{
    const Agent agent = m_agents->chosen();
    if (m_busy || agent.id.isEmpty())
        return;
    setBusy(true);
    const QString query = QStringLiteral("?botUsername=")
                          + QString::fromLatin1(QUrl::toPercentEncoding(agent.username));
    const int generation = m_generation;
    m_api->post(path + query, body, [this, agent, generation](const ApiResponse &response) {
        if (generation == m_generation)
            onAnswer(agent.id, response);
    });
}

void Summaries::onAnswer(const QString &agentId, const ApiResponse &response)
{
    setBusy(false);
    const QJsonObject answer = response.json.object();
    const QString postId = text(answer, "postid");
    const QString channelId = text(answer, "channelid");
    if (response.ok() && !postId.isEmpty() && !channelId.isEmpty())
        emit started(agentId, channelId, postId);
    else
        emit failed(tr("Could not ask for a summary: %1")
                        .arg(response.ok() ? tr("The server's answer was not understood.")
                                           : response.error.message));
}

void Summaries::clear()
{
    ++m_generation;
    setBusy(false);
}

void Summaries::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}
