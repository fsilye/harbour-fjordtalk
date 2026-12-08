// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ScheduledPosts.h"
#include "network/ApiClient.h"

#include <algorithm>

namespace {

const QString ConfigPath = QStringLiteral("/api/v4/config/client?format=old");
const QString LicensePath = QStringLiteral("/api/v4/license/client?format=old");
const QString SchedulePath = QStringLiteral("/api/v4/posts/schedule");

QString listPath(const QString &teamId)
{
    return QStringLiteral("/api/v4/posts/scheduled/team/%1?includeDirectChannels=true").arg(teamId);
}

bool isOn(const ApiResponse &response, const char *key)
{
    return response.json.object().value(QLatin1String(key)).toString() == QLatin1String("true");
}

} // namespace

ScheduledPosts::ScheduledPosts(ApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
}

bool ScheduledPosts::enabled() const
{
    return m_enabled;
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
    m_known = false;
    m_checking = false;
    setEnabled(false);
    setSending(false);
    setPosts(QVector<ScheduledPost>());
}

void ScheduledPosts::check()
{
    if (m_known || m_checking || m_userId.isEmpty())
        return;
    m_checking = true;
    const int generation = m_generation;
    m_api->get(ConfigPath, [this, generation](const ApiResponse &response) {
        if (generation != m_generation)
            return;
        if (response.ok() && isOn(response, "ScheduledPosts")) {
            checkLicense(generation);
            return;
        }
        m_checking = false;
        m_known = response.ok();
    });
}

void ScheduledPosts::checkLicense(int generation)
{
    m_api->get(LicensePath, [this, generation](const ApiResponse &response) {
        if (generation != m_generation)
            return;
        m_checking = false;
        m_known = response.ok();
        setEnabled(response.ok() && isOn(response, "IsLicensed"));
        fetchNow();
    });
}

void ScheduledPosts::fetch(const QString &teamId)
{
    if (teamId != m_teamId) {
        ++m_edits;
        m_teamId = teamId;
        setPosts(QVector<ScheduledPost>());
    }
    if (m_known)
        fetchNow();
    else
        check(); // and then fetchNow()
}

// Without an answer the list stays as it was.
void ScheduledPosts::fetchNow()
{
    if (!m_enabled || m_teamId.isEmpty())
        return;
    const int generation = m_generation;
    const int edits = m_edits;
    m_api->get(listPath(m_teamId), [this, generation, edits](const ApiResponse &response) {
        if (generation == m_generation && edits == m_edits && m_removing == 0 && response.ok())
            setPosts(ScheduledPost::listFromJson(response.json.object()));
    });
}

void ScheduledPosts::schedule(const QString &channelId, const QString &rootId,
                              const QString &message, const QStringList &fileIds, double at)
{
    if (m_sending || (message.trimmed().isEmpty() && fileIds.isEmpty()))
        return;
    setSending(true);
    const QJsonObject body{{QStringLiteral("user_id"), m_userId},
                           {QStringLiteral("channel_id"), channelId},
                           {QStringLiteral("root_id"), rootId},
                           {QStringLiteral("message"), message},
                           {QStringLiteral("file_ids"), QJsonArray::fromStringList(fileIds)},
                           {QStringLiteral("scheduled_at"), at}};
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

void ScheduledPosts::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    emit enabledChanged();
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
