// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "PostsModel.h"
#include "core/Markdown.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QJsonObject>

namespace {

const QString CreatePostPath = QStringLiteral("/api/v4/posts");
const int PageSize = 60;

QString postsPath(const QString &channelId)
{
    return QStringLiteral("/api/v4/channels/%1/posts?page=0&per_page=%2")
        .arg(channelId)
        .arg(PageSize);
}

QJsonObject postBody(const QString &channelId, const QString &message)
{
    QJsonObject body;
    body.insert(QStringLiteral("channel_id"), channelId);
    body.insert(QStringLiteral("message"), message);
    return body;
}

} // namespace

PostsModel::PostsModel(ApiClient *api, UserDirectory *users, QObject *parent)
    : QAbstractListModel(parent)
    , m_api(api)
    , m_users(users)
{
}

int PostsModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_posts.size();
}

QVariant PostsModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_posts.size())
        return QVariant();
    const Post &post = m_posts.at(index.row());
    switch (role) {
    case IdRole: return post.id;
    case AuthorRole: return author(post);
    case HtmlRole: return post.html;
    case CreatedAtRole: return post.createdAt;
    case OwnRole: return post.userId == m_userId;
    case SystemRole: return post.system;
    case AvatarUrlRole: return m_users->avatarUrl(post.userId);
    case DayStartRole: return dayStart(index.row());
    case GroupStartRole: return !sameGroup(index.row(), index.row() + 1);
    case GroupEndRole: return !sameGroup(index.row(), index.row() - 1);
    default: return QVariant();
    }
}

QHash<int, QByteArray> PostsModel::roleNames() const
{
    return {
        {IdRole, "postId"},
        {AuthorRole, "author"},
        {HtmlRole, "html"},
        {CreatedAtRole, "createdAt"},
        {OwnRole, "own"},
        {SystemRole, "system"},
        {AvatarUrlRole, "avatarUrl"},
        {DayStartRole, "dayStart"},
        {GroupStartRole, "groupStart"},
        {GroupEndRole, "groupEnd"},
    };
}

bool PostsModel::busy() const
{
    return m_busy;
}

bool PostsModel::sending() const
{
    return m_sending;
}

QString PostsModel::errorText() const
{
    return m_errorText;
}

void PostsModel::setUserId(const QString &userId)
{
    m_userId = userId;
}

void PostsModel::load(const QString &channelId)
{
    clear();
    m_channelId = channelId;
    setBusy(true);
    const int request = m_request;
    m_api->get(postsPath(channelId), [this, request](const ApiResponse &response) {
        onPostsReply(response, request);
    });
}

void PostsModel::send(const QString &message)
{
    if (m_sending || m_channelId.isEmpty() || message.trimmed().isEmpty())
        return;
    setSending(true);
    setErrorText(QString());
    const int request = m_request;
    m_api->post(CreatePostPath, postBody(m_channelId, message),
                [this, request](const ApiResponse &response) { onSendReply(response, request); });
}

QString PostsModel::render(const QString &markdown) const
{
    return Markdown::toStyledText(markdown);
}

void PostsModel::clear()
{
    ++m_request;
    m_channelId.clear();
    setBusy(false);
    setSending(false);
    setPosts(QVector<Post>());
    setErrorText(QString());
}

void PostsModel::onPostsReply(const ApiResponse &response, int request)
{
    if (request != m_request)
        return;
    if (!response.ok()) {
        setBusy(false);
        setErrorText(response.error.message);
        return;
    }
    const QVector<Post> posts = Post::listFromJson(response.json.object());
    m_users->resolve(authorIds(posts), [this, posts, request]() {
        if (request != m_request)
            return;
        setPosts(posts);
        setBusy(false);
    });
}

void PostsModel::onSendReply(const ApiResponse &response, int request)
{
    if (request != m_request)
        return;
    setSending(false);
    if (!response.ok()) {
        setErrorText(tr("Could not send the message: %1").arg(response.error.message));
        return;
    }
    emit sent();
    const Post post = Post::fromJson(response.json.object());
    m_users->resolve(QStringList(post.userId), [this, post, request]() {
        if (request == m_request)
            addNewest(post);
    });
}

void PostsModel::addNewest(const Post &post)
{
    beginInsertRows(QModelIndex(), 0, 0);
    m_posts.prepend(post);
    endInsertRows();
    emit countChanged();
    // The previous newest message may no longer end its group.
    if (m_posts.size() > 1)
        emit dataChanged(index(1), index(1), {GroupEndRole});
}

bool PostsModel::sameGroup(int row, int otherRow) const
{
    if (otherRow < 0 || otherRow >= m_posts.size())
        return false;
    const Post &a = m_posts.at(row);
    const Post &b = m_posts.at(otherRow);
    const qint64 gap = qAbs(a.createdAt.secsTo(b.createdAt));
    return !a.system && !b.system && a.userId == b.userId
        && a.createdAt.date() == b.createdAt.date() && gap <= GroupGapMinutes * 60;
}

bool PostsModel::dayStart(int row) const
{
    const int older = row + 1;
    return older >= m_posts.size()
        || m_posts.at(older).createdAt.date() != m_posts.at(row).createdAt.date();
}

QString PostsModel::author(const Post &post) const
{
    const QString name = m_users->username(post.userId);
    return name.isEmpty() ? tr("Unknown user") : name;
}

void PostsModel::setPosts(QVector<Post> posts)
{
    beginResetModel();
    m_posts = std::move(posts);
    endResetModel();
    emit countChanged();
}

void PostsModel::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void PostsModel::setSending(bool sending)
{
    if (m_sending == sending)
        return;
    m_sending = sending;
    emit sendingChanged();
}

void PostsModel::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
