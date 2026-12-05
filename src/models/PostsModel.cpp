// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "PostsModel.h"
#include "core/EmojiData.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QSet>
#include <QUrl>
#include <QVariantMap>

#include <algorithm>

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
    m_typingTimer.setInterval(1000);
    connect(&m_typingTimer, &QTimer::timeout, this, &PostsModel::expireTyping);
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
    case FilesRole: return filesFor(post);
    case RootIdRole: return post.rootId;
    case ReplyToRole: return replyTo(post);
    case SnippetRole: return post.snippet();
    case ReactionsRole: return reactionsFor(post);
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
        {FilesRole, "files"},
        {RootIdRole, "rootId"},
        {ReplyToRole, "replyTo"},
        {SnippetRole, "snippet"},
        {ReactionsRole, "reactions"},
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

void PostsModel::send(const QString &message, const QStringList &fileIds, const QString &rootId)
{
    if (m_sending || m_channelId.isEmpty() || (message.trimmed().isEmpty() && fileIds.isEmpty()))
        return;
    setSending(true);
    setErrorText(QString());
    QJsonObject body = postBody(m_channelId, message);
    if (!fileIds.isEmpty())
        body.insert(QStringLiteral("file_ids"), QJsonArray::fromStringList(fileIds));
    if (!rootId.isEmpty())
        body.insert(QStringLiteral("root_id"), rootId);
    const int request = m_request;
    m_api->post(CreatePostPath, body,
                [this, request](const ApiResponse &response) { onSendReply(response, request); });
}

void PostsModel::addReaction(const QString &postId, const QString &emojiName)
{
    const int row = rowOfPost(postId);
    if (row >= 0 && !hasOwnReaction(row, emojiName)) {
        setOwnReaction(row, emojiName, true);
        sendReaction(postId, emojiName, true);
    }
}

void PostsModel::toggleReaction(const QString &postId, const QString &emojiName)
{
    const int row = rowOfPost(postId);
    if (row < 0)
        return;
    const bool on = !hasOwnReaction(row, emojiName);
    setOwnReaction(row, emojiName, on);
    sendReaction(postId, emojiName, on);
}

void PostsModel::clear()
{
    ++m_request;
    m_typing.clear();
    m_typingTimer.stop();
    emit typingChanged();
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
    showNewPost(response, request);
}

void PostsModel::showNewPost(const ApiResponse &response, int request)
{
    const Post post = Post::fromJson(response.json.object());
    m_users->resolve(QStringList(post.userId), [this, post, request]() {
        if (request == m_request)
            addNewest(post);
    });
}

// For QML: id, name, image / video, and the thumbnail and preview addresses
// (loaded with the session token, see AuthorizedNetworkFactory).
QVariantList PostsModel::filesFor(const Post &post) const
{
    const QString base = m_api->server().toString(QUrl::FullyEncoded)
                         + QStringLiteral("/api/v4/files/");
    QVariantList files;
    for (const PostFile &file : post.files) {
        QVariantMap map;
        map.insert(QStringLiteral("id"), file.id);
        map.insert(QStringLiteral("name"), file.name);
        map.insert(QStringLiteral("image"), file.isImage() || file.mimeType.isEmpty());
        map.insert(QStringLiteral("video"), file.isVideo());
        map.insert(QStringLiteral("thumbnail"), base + file.id + QStringLiteral("/thumbnail"));
        map.insert(QStringLiteral("preview"), base + file.id + QStringLiteral("/preview"));
        files.append(map);
    }
    return files;
}

void PostsModel::applyPosted(const QJsonObject &json)
{
    const Post post = Post::fromJson(json);
    if (post.channelId != m_channelId || rowOfPost(post.id) >= 0)
        return;
    stopTyping(post.userId);
    const int request = m_request;
    m_users->resolve(QStringList(post.userId), [this, post, request]() {
        if (request != m_request || rowOfPost(post.id) >= 0)
            return;
        addNewest(post);
        if (post.userId != m_userId)
            emit received(post.channelId);
    });
}

void PostsModel::applyTyping(const QString &channelId, const QString &userId)
{
    if (channelId != m_channelId || userId == m_userId || userId.isEmpty())
        return;
    const bool known = m_typing.contains(userId);
    m_typing.insert(userId, QDateTime::currentMSecsSinceEpoch() + TypingSeconds * 1000);
    m_typingTimer.start();
    if (known)
        return;
    m_users->resolve(QStringList(userId), [this]() { emit typingChanged(); });
}

QString PostsModel::typingText() const
{
    QStringList names;
    for (auto it = m_typing.constBegin(); it != m_typing.constEnd(); ++it) {
        const QString name = m_users->username(it.key());
        if (!name.isEmpty())
            names.append(name);
    }
    names.sort();
    if (names.isEmpty())
        return QString();
    if (names.size() == 1)
        return tr("%1 is typing...").arg(names.first());
    if (names.size() == 2)
        return tr("%1 and %2 are typing...").arg(names.at(0), names.at(1));
    return tr("Several people are typing...");
}

void PostsModel::stopTyping(const QString &userId)
{
    if (m_typing.remove(userId) > 0)
        emit typingChanged();
}

void PostsModel::expireTyping()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    bool changed = false;
    for (auto it = m_typing.begin(); it != m_typing.end();) {
        if (it.value() <= now) {
            it = m_typing.erase(it);
            changed = true;
        } else {
            ++it;
        }
    }
    if (m_typing.isEmpty())
        m_typingTimer.stop();
    if (changed)
        emit typingChanged();
}

void PostsModel::applyEdited(const QJsonObject &json)
{
    const Post post = Post::fromJson(json);
    const int row = rowOfPost(post.id);
    if (row < 0)
        return;
    m_posts[row] = post;
    emit dataChanged(index(row), index(row));
}

void PostsModel::applyDeleted(const QJsonObject &json)
{
    const int row = rowOfPost(json.value(QStringLiteral("id")).toString());
    if (row < 0)
        return;
    beginRemoveRows(QModelIndex(), row, row);
    m_posts.removeAt(row);
    endRemoveRows();
    emit countChanged();
}

// The user's own reactions are already shown (setOwnReaction).
void PostsModel::applyReaction(const QJsonObject &reaction, bool added)
{
    const int row = rowOfPost(reaction.value(QStringLiteral("post_id")).toString());
    const QString userId = reaction.value(QStringLiteral("user_id")).toString();
    const QString name = reaction.value(QStringLiteral("emoji_name")).toString();
    if (row < 0 || userId == m_userId)
        return;
    QVector<PostReaction> &reactions = m_posts[row].reactions;
    reactions.erase(std::remove_if(reactions.begin(), reactions.end(),
                                   [&](const PostReaction &r) {
                                       return r.emojiName == name && r.userId == userId;
                                   }),
                    reactions.end());
    if (added)
        reactions.append({name, userId, QDateTime::currentMSecsSinceEpoch()});
    emit dataChanged(index(row), index(row), {ReactionsRole});
}

void PostsModel::addNewest(const Post &post)
{
    if (rowOfPost(post.id) >= 0)
        return; // already here, e.g. sent by us and also seen live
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

// One entry per emoji, in the order they were first used:
// { name, count, own, imageUrl } (imageUrl empty for unknown emoji).
QVariantList PostsModel::reactionsFor(const Post &post) const
{
    QStringList order;
    QHash<QString, int> counts;
    QSet<QString> own;
    for (const PostReaction &reaction : post.reactions) {
        if (!counts.contains(reaction.emojiName))
            order.append(reaction.emojiName);
        counts[reaction.emojiName] += 1;
        if (reaction.userId == m_userId)
            own.insert(reaction.emojiName);
    }
    QVariantList list;
    for (const QString &name : order)
        list.append(QVariantMap{{QStringLiteral("name"), name},
                                {QStringLiteral("count"), counts.value(name)},
                                {QStringLiteral("own"), own.contains(name)},
                                {QStringLiteral("imageUrl"),
                                 EmojiData::instance().imageUrlForName(name)}});
    return list;
}

// "author: first words" of the post this one replies to, when it is loaded.
QString PostsModel::replyTo(const Post &post) const
{
    if (post.rootId.isEmpty())
        return QString();
    const int row = rowOfPost(post.rootId);
    if (row < 0)
        return QStringLiteral("\u2026");
    const Post &root = m_posts.at(row);
    return author(root) + QStringLiteral(": ") + root.snippet();
}

int PostsModel::rowOfPost(const QString &postId) const
{
    for (int row = 0; row < m_posts.size(); ++row) {
        if (m_posts.at(row).id == postId)
            return row;
    }
    return -1;
}

bool PostsModel::hasOwnReaction(int row, const QString &emojiName) const
{
    const QVector<PostReaction> &reactions = m_posts.at(row).reactions;
    return std::any_of(reactions.cbegin(), reactions.cend(), [&](const PostReaction &r) {
        return r.emojiName == emojiName && r.userId == m_userId;
    });
}

// Shown at once; sendReaction() undoes it if the server says no.
void PostsModel::setOwnReaction(int row, const QString &emojiName, bool on)
{
    QVector<PostReaction> &reactions = m_posts[row].reactions;
    if (on) {
        reactions.append({emojiName, m_userId, QDateTime::currentMSecsSinceEpoch()});
    } else {
        reactions.erase(std::remove_if(reactions.begin(), reactions.end(),
                                       [&](const PostReaction &r) {
                                           return r.emojiName == emojiName && r.userId == m_userId;
                                       }),
                        reactions.end());
    }
    emit dataChanged(index(row), index(row), {ReactionsRole});
}

// POST /api/v4/reactions or DELETE /users/{me}/posts/{post}/reactions/{name}.
void PostsModel::sendReaction(const QString &postId, const QString &emojiName, bool on)
{
    const int request = m_request;
    auto undo = [this, postId, emojiName, on, request](const ApiResponse &response) {
        if (request != m_request || response.ok())
            return;
        const int row = rowOfPost(postId);
        if (row >= 0)
            setOwnReaction(row, emojiName, !on);
        setErrorText(tr("Could not change the reaction: %1").arg(response.error.message));
    };
    if (!on) {
        m_api->deleteResource(QStringLiteral("/api/v4/users/%1/posts/%2/reactions/%3")
                                  .arg(m_userId, postId, emojiName), undo);
        return;
    }
    QJsonObject body;
    body.insert(QStringLiteral("user_id"), m_userId);
    body.insert(QStringLiteral("post_id"), postId);
    body.insert(QStringLiteral("emoji_name"), emojiName);
    m_api->post(QStringLiteral("/api/v4/reactions"), body, undo);
}
