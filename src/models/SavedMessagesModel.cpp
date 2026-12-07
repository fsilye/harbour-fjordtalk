// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "SavedMessagesModel.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QStringList>

#include <algorithm>
#include <memory>

namespace {

const QString ChannelsPath = QStringLiteral("/api/v4/users/me/channels");

QString savedPath(int page)
{
    return QStringLiteral("/api/v4/users/me/posts/flagged?page=%1&per_page=%2")
        .arg(page)
        .arg(SavedMessagesModel::PageSize);
}

QString fileNames(const Post &post)
{
    QStringList names;
    for (const PostFile &file : post.files)
        names.append(file.name);
    return names.join(QStringLiteral(", "));
}

} // namespace

SavedMessagesModel::SavedMessagesModel(ApiClient *api, UserDirectory *users, QObject *parent)
    : QAbstractListModel(parent)
    , m_api(api)
    , m_users(users)
{
}

int SavedMessagesModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_posts.size();
}

QVariant SavedMessagesModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_posts.size())
        return QVariant();
    const Post &post = m_posts.at(index.row());
    switch (role) {
    case PostIdRole: return post.id;
    case PostAtRole: return static_cast<double>(post.createdAt.toMSecsSinceEpoch());
    case AuthorRole: return m_users->username(post.userId);
    case HtmlRole: return post.html;
    case SnippetRole: return post.snippet();
    case FileNamesRole: return fileNames(post);
    case CreatedAtRole: return post.createdAt;
    case ChannelIdRole: return post.channelId;
    case ChannelNameRole: return channelName(m_channels.value(post.channelId));
    case ChannelTypeRole: return m_channels.value(post.channelId).type;
    default: return QVariant();
    }
}

QHash<int, QByteArray> SavedMessagesModel::roleNames() const
{
    return {
        {PostIdRole, "postId"},
        {PostAtRole, "postAt"},
        {AuthorRole, "author"},
        {HtmlRole, "html"},
        {SnippetRole, "snippet"},
        {FileNamesRole, "fileNames"},
        {CreatedAtRole, "createdAt"},
        {ChannelIdRole, "channelId"},
        {ChannelNameRole, "channelName"},
        {ChannelTypeRole, "channelType"},
    };
}

bool SavedMessagesModel::busy() const
{
    return m_busy;
}

QString SavedMessagesModel::errorText() const
{
    return m_errorText;
}

void SavedMessagesModel::setUserId(const QString &userId)
{
    clear();
    m_userId = userId;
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
    m_channels.clear();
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
    const auto it = std::find_if(m_posts.cbegin(), m_posts.cend(),
                                 [&postId](const Post &post) { return post.id == postId; });
    if (it != m_posts.cend()) {
        const int row = static_cast<int>(it - m_posts.cbegin());
        beginRemoveRows(QModelIndex(), row, row);
        m_posts.remove(row);
        endRemoveRows();
        emit countChanged();
    }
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
    if (!found.isEmpty() && page + 1 < MaxPages)
        fetchPage(page + 1, posts, request);
    else
        fetchChannels(posts, request);
}

void SavedMessagesModel::fetchChannels(const QVector<Post> &posts, int request)
{
    if (missingChannels(posts).isEmpty()) {
        resolveNames(posts, request);
        return;
    }
    m_api->get(ChannelsPath, [this, posts, request](const ApiResponse &response) {
        if (request != m_request)
            return;
        for (const Channel &channel : Channel::listFromJson(response.json.array()))
            m_channels.insert(channel.id, channel);
        fetchMissing(posts, request);
    });
}

void SavedMessagesModel::fetchMissing(const QVector<Post> &posts, int request)
{
    const QStringList missing = missingChannels(posts);
    if (missing.isEmpty()) {
        resolveNames(posts, request);
        return;
    }
    auto waiting = std::make_shared<int>(missing.size());
    for (const QString &id : missing) {
        m_api->get(QStringLiteral("/api/v4/channels/") + id, [=](const ApiResponse &response) {
            if (request != m_request)
                return;
            if (response.ok())
                m_channels.insert(id, Channel::fromJson(response.json.object()));
            if (--*waiting == 0)
                resolveNames(posts, request);
        });
    }
}

QStringList SavedMessagesModel::missingChannels(const QVector<Post> &posts) const
{
    QStringList ids;
    for (const Post &post : posts) {
        if (!m_channels.contains(post.channelId) && !ids.contains(post.channelId))
            ids.append(post.channelId);
    }
    return ids;
}

void SavedMessagesModel::resolveNames(const QVector<Post> &posts, int request)
{
    QStringList ids = authorIds(posts);
    for (const Post &post : posts)
        ids.append(m_channels.value(post.channelId).partnerId(m_userId));
    ids.removeAll(QString());
    ids.removeDuplicates();
    m_users->resolve(ids, [this, posts, request]() {
        if (request != m_request)
            return;
        show(posts);
        setBusy(false);
    });
}

QString SavedMessagesModel::channelName(const Channel &channel) const
{
    const QString partner = m_users->username(channel.partnerId(m_userId));
    return partner.isEmpty() ? channel.displayName : partner;
}

void SavedMessagesModel::show(QVector<Post> posts)
{
    posts.erase(std::remove_if(posts.begin(), posts.end(),
                               [this](const Post &post) { return m_removed.contains(post.id); }),
                posts.end());
    beginResetModel();
    m_posts = posts;
    endResetModel();
    emit countChanged();
}

void SavedMessagesModel::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void SavedMessagesModel::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
