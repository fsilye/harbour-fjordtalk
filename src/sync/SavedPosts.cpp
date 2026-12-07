// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "SavedPosts.h"
#include "network/ApiClient.h"

namespace {

const QString PreferencesPath = QStringLiteral("/api/v4/users/me/preferences");
const QString Category = QStringLiteral("flagged_post");
const int NotFound = 404; // the user has not saved any

QJsonArray preference(const QString &userId, const QString &postId)
{
    return {QJsonObject{{QStringLiteral("user_id"), userId},
                        {QStringLiteral("category"), Category},
                        {QStringLiteral("name"), postId},
                        {QStringLiteral("value"), QStringLiteral("true")}}};
}

} // namespace

SavedPosts::SavedPosts(ApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
}

int SavedPosts::revision() const
{
    return m_revision;
}

void SavedPosts::setUserId(const QString &userId)
{
    ++m_generation;
    m_userId = userId;
    m_ids.clear();
    m_sending.clear();
    ++m_revision;
    emit changed();
}

void SavedPosts::refresh()
{
    const int generation = m_generation;
    const int edits = m_edits;
    m_api->get(PreferencesPath + QLatin1Char('/') + Category,
               [this, generation, edits](const ApiResponse &response) {
                   if (generation == m_generation && edits == m_edits && m_sending.isEmpty())
                       take(response);
               });
}

void SavedPosts::take(const ApiResponse &response)
{
    if (!response.ok() && response.status != NotFound)
        return;
    QSet<QString> ids;
    for (const QJsonValue &value : response.json.array())
        ids.insert(value.toObject().value(QStringLiteral("name")).toString());
    if (ids == m_ids)
        return;
    m_ids = ids;
    ++m_revision;
    emit changed();
}

bool SavedPosts::isSaved(const QString &postId) const
{
    return m_ids.contains(postId);
}

void SavedPosts::setSaved(const QString &postId, bool saved)
{
    if (postId.isEmpty() || (isSaved(postId) == saved && m_sending.contains(postId)))
        return;
    ++m_edits;
    show(postId, saved);
    if (!m_sending.contains(postId))
        send(postId);
}

void SavedPosts::show(const QString &postId, bool saved)
{
    if (saved)
        m_ids.insert(postId);
    else
        m_ids.remove(postId);
    ++m_revision;
    emit changed();
    if (!saved)
        emit removed(postId);
}

void SavedPosts::send(const QString &postId)
{
    const bool saved = isSaved(postId);
    const int generation = m_generation;
    m_sending.insert(postId);
    auto done = [this, postId, saved, generation](const ApiResponse &response) {
        if (generation == m_generation)
            finish(postId, saved, response);
    };
    if (saved)
        m_api->put(PreferencesPath, preference(m_userId, postId), done);
    else
        m_api->post(PreferencesPath + QStringLiteral("/delete"), preference(m_userId, postId),
                    done);
}

// The user may have changed it again meanwhile; the last choice counts.
void SavedPosts::finish(const QString &postId, bool saved, const ApiResponse &response)
{
    ++m_edits;
    m_sending.remove(postId);
    if (isSaved(postId) != saved) {
        send(postId);
        return;
    }
    if (!response.ok())
        show(postId, !saved);
    if (isSaved(postId))
        emit this->saved(postId);
    if (!response.ok())
        emit failed(tr("Could not change the saved messages: %1").arg(response.error.message));
}
