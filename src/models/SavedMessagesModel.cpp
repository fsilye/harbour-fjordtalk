// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "SavedMessagesModel.h"
#include "network/ApiClient.h"

#include <algorithm>

namespace {

QString savedPath(int page)
{
    return QStringLiteral("/api/v4/users/me/posts/flagged?page=%1&per_page=%2")
        .arg(page)
        .arg(SavedMessagesModel::PageSize);
}

} // namespace

SavedMessagesModel::SavedMessagesModel(ApiClient *api, UserDirectory *users, QObject *parent)
    : MessageListModel(api, users, parent)
{
}

void SavedMessagesModel::setUserId(const QString &userId)
{
    clear();
    MessageListModel::setUserId(userId);
}

void SavedMessagesModel::load()
{
    m_inUse = true;
    ++m_request;
    setErrorText(QString());
    setBusy(true);
    fetchPage(0, QVector<Post>(), m_request);
}

void SavedMessagesModel::update()
{
    if (m_inUse)
        load();
}

void SavedMessagesModel::clear()
{
    ++m_request;
    m_inUse = false;
    forgetChannels();
    m_removed.clear();
    show(QVector<Post>());
    setBusy(false);
    setErrorText(QString());
}

void SavedMessagesModel::remove(const QString &postId)
{
    if (!m_inUse)
        return;
    m_removed.insert(postId);
    const auto it = std::find_if(posts().cbegin(), posts().cend(),
                                 [&postId](const Post &post) { return post.id == postId; });
    if (it != posts().cend())
        removeRow(static_cast<int>(it - posts().cbegin()));
}

void SavedMessagesModel::add(const QString &postId)
{
    m_removed.remove(postId);
    update();
}

void SavedMessagesModel::fetchPage(int page, QVector<Post> posts, int request)
{
    m_api->get(savedPath(page), [this, page, posts, request](const ApiResponse &response) {
        if (request == m_request)
            onPage(response, page, posts, request);
    });
}

// The server leaves out messages the user may not read, so only an empty
// page is surely the last.
void SavedMessagesModel::onPage(const ApiResponse &response, int page, QVector<Post> posts,
                                int request)
{
    if (!response.ok()) {
        setBusy(false);
        setErrorText(response.error.message);
        return;
    }
    const QVector<Post> found = Post::listFromJson(response.json.object());
    posts += found;
    if (!found.isEmpty() && page + 1 < MaxPages) {
        fetchPage(page + 1, posts, request);
        return;
    }
    find(posts, request, [this, posts]() {
        show(posts);
        setBusy(false);
    });
}

void SavedMessagesModel::show(QVector<Post> posts)
{
    posts.erase(std::remove_if(posts.begin(), posts.end(),
                               [this](const Post &post) { return m_removed.contains(post.id); }),
                posts.end());
    setPosts(posts);
}
