// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "MessageListModel.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QStringList>

#include <memory>

namespace {

const QString ChannelsPath = QStringLiteral("/api/v4/users/me/channels");

QString fileNames(const Post &post)
{
    QStringList names;
    for (const PostFile &file : post.files)
        names.append(file.name);
    return names.join(QStringLiteral(", "));
}

} // namespace

MessageListModel::MessageListModel(ApiClient *api, UserDirectory *users, QObject *parent)
    : QAbstractListModel(parent)
    , m_api(api)
    , m_users(users)
{
}

int MessageListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_posts.size();
}

QVariant MessageListModel::data(const QModelIndex &index, int role) const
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

QHash<int, QByteArray> MessageListModel::roleNames() const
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

bool MessageListModel::busy() const
{
    return m_busy;
}

QString MessageListModel::errorText() const
{
    return m_errorText;
}

void MessageListModel::setUserId(const QString &userId)
{
    m_userId = userId;
}

void MessageListModel::find(const QVector<Post> &posts, int request, std::function<void()> done)
{
    if (missingChannels(posts).isEmpty()) {
        resolveNames(posts, request, done);
        return;
    }
    m_api->get(ChannelsPath, [this, posts, request, done](const ApiResponse &response) {
        if (request != m_request)
            return;
        for (const Channel &channel : Channel::listFromJson(response.json.array()))
            m_channels.insert(channel.id, channel);
        fetchMissing(posts, request, done);
    });
}

void MessageListModel::fetchMissing(const QVector<Post> &posts, int request,
                                    std::function<void()> done)
{
    const QStringList missing = missingChannels(posts);
    if (missing.isEmpty()) {
        resolveNames(posts, request, done);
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
                resolveNames(posts, request, done);
        });
    }
}

QStringList MessageListModel::missingChannels(const QVector<Post> &posts) const
{
    QStringList ids;
    for (const Post &post : posts) {
        if (!m_channels.contains(post.channelId) && !ids.contains(post.channelId))
            ids.append(post.channelId);
    }
    return ids;
}

void MessageListModel::resolveNames(const QVector<Post> &posts, int request,
                                    std::function<void()> done)
{
    QStringList ids = authorIds(posts);
    for (const Post &post : posts)
        ids.append(m_channels.value(post.channelId).partnerId(m_userId));
    ids.removeAll(QString());
    ids.removeDuplicates();
    m_users->resolve(ids, [this, request, done]() {
        if (request == m_request)
            done();
    });
}

QString MessageListModel::channelName(const Channel &channel) const
{
    const QString partner = m_users->username(channel.partnerId(m_userId));
    return partner.isEmpty() ? channel.displayName : partner;
}

void MessageListModel::forgetChannels()
{
    m_channels.clear();
}

const QVector<Post> &MessageListModel::posts() const
{
    return m_posts;
}

void MessageListModel::setPosts(const QVector<Post> &posts)
{
    beginResetModel();
    m_posts = posts;
    endResetModel();
    emit countChanged();
}

void MessageListModel::appendPosts(const QVector<Post> &posts)
{
    if (posts.isEmpty())
        return;
    beginInsertRows(QModelIndex(), m_posts.size(), m_posts.size() + posts.size() - 1);
    m_posts += posts;
    endInsertRows();
    emit countChanged();
}

void MessageListModel::removeRow(int row)
{
    beginRemoveRows(QModelIndex(), row, row);
    m_posts.remove(row);
    endRemoveRows();
    emit countChanged();
}

void MessageListModel::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void MessageListModel::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
