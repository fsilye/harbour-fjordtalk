// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ScheduledPosts.h"
#include "ServerFeatures.h"
#include "core/PostPriority.h"
#include "network/ApiClient.h"

#include <algorithm>

namespace {

const QString SchedulePath = QStringLiteral("/api/v4/posts/schedule");

QString listPath(const QString &teamId)
{
    return QStringLiteral("/api/v4/posts/scheduled/team/%1?includeDirectChannels=true").arg(teamId);
}

} // namespace

ScheduledPosts::ScheduledPosts(ApiClient *api, ServerFeatures *features, QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_features(features)
{
    connect(features, &ServerFeatures::changed, this, &ScheduledPosts::fetchNow);
}

bool ScheduledPosts::sending() const
{
    return m_sending;
}

QVector<ScheduledPost> ScheduledPosts::posts() const
{
    return m_posts;
}

void ScheduledPosts::setUserId(const QString &userId)
{
    ++m_generation;
    m_userId = userId;
    m_teamId.clear();
    m_removing = 0;
    setSending(false);
    setPosts(QVector<ScheduledPost>());
}

void ScheduledPosts::fetch(const QString &teamId)
{
    if (teamId != m_teamId) {
        ++m_edits;
        m_teamId = teamId;
        setPosts(QVector<ScheduledPost>());
    }
    fetchNow();
    m_features->check(); // when not known yet; then fetchNow()
}

// Without an answer the list stays as it was.
void ScheduledPosts::fetchNow()
{
    if (!m_features->scheduledMessages() || m_teamId.isEmpty())
        return;
    const int generation = m_generation;
    const int edits = m_edits;
    m_api->get(listPath(m_teamId), [this, generation, edits](const ApiResponse &response) {
        if (generation == m_generation && edits == m_edits && m_removing == 0 && response.ok())
            setPosts(ScheduledPost::listFromJson(response.json.object()));
    });
}

void ScheduledPosts::schedule(const QString &channelId, const QString &rootId,
                              const QString &message, const QStringList &fileIds, double at,
                              const QString &priority)
{
    if (m_sending || (message.trimmed().isEmpty() && fileIds.isEmpty()))
        return;
    setSending(true);
    QJsonObject body{{QStringLiteral("user_id"), m_userId},
                     {QStringLiteral("channel_id"), channelId},
                     {QStringLiteral("root_id"), rootId},
                     {QStringLiteral("message"), message},
                     {QStringLiteral("file_ids"), QJsonArray::fromStringList(fileIds)},
                     {QStringLiteral("scheduled_at"), at}};
    if (!priority.isEmpty())
        body.insert(QStringLiteral("priority"), PostPriority::changed(body, priority));
    const int generation = m_generation;
    m_api->post(SchedulePath, body,
                [this, generation, channelId, rootId](const ApiResponse &response) {
                    if (generation == m_generation)
                        onScheduled(response, channelId, rootId);
                });
}

// Still "sending" while others hear of it, so that the text is not taken for
// a new draft.
void ScheduledPosts::onScheduled(const ApiResponse &response, const QString &channelId,
                                 const QString &rootId)
{
    if (response.ok()) {
        ++m_edits;
        emit accepted(channelId, rootId);
        emit scheduled(channelId, rootId);
        fetchNow();
    } else {
        emit scheduleFailed(channelId, response.error.message);
    }
    setSending(false);
}

void ScheduledPosts::remove(const QString &id)
{
    QVector<ScheduledPost> left = m_posts;
    left.erase(std::remove_if(left.begin(), left.end(),
                              [&id](const ScheduledPost &post) { return post.id == id; }),
               left.end());
    if (left.size() == m_posts.size())
        return;
    ++m_edits;
    ++m_removing;
    setPosts(left);
    const int generation = m_generation;
    m_api->deleteResource(SchedulePath + QLatin1Char('/') + id,
                          [this, generation](const ApiResponse &response) {
                              if (generation == m_generation)
                                  onRemoved(response);
                          });
}

// The server's list tells what is left, also when it could not be deleted,
// e.g. because it has just been sent.
void ScheduledPosts::onRemoved(const ApiResponse &response)
{
    ++m_edits;
    --m_removing;
    if (!response.ok())
        emit removeFailed(response.error.message);
    fetchNow();
}

void ScheduledPosts::setSending(bool sending)
{
    if (m_sending == sending)
        return;
    m_sending = sending;
    emit sendingChanged();
}

void ScheduledPosts::setPosts(const QVector<ScheduledPost> &posts)
{
    if (posts == m_posts)
        return;
    m_posts = posts;
    emit changed();
}
