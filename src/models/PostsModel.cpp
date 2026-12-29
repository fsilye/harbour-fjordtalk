// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "PostsModel.h"
#include "core/EmojiData.h"
#include "core/PostPriority.h"
#include "core/ServerUrl.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QSet>
#include <QUrl>
#include <QVariantMap>

#include <algorithm>
#include <iterator>
#include <memory>

namespace {

QVariantList messageAttachmentsOf(const Post &post)
{
    QVariantList list;
    for (const MessageAttachment &attachment : post.messageAttachments)
        list.append(attachment.toVariant());
    return list;
}

const QString CreatePostPath = QStringLiteral("/api/v4/posts");
const int PageSize = 60;
const int NotFound = 404;
const int MaxSince = 1000; // the most the server sends for ?since=

// The server counts the replies (reply_count) only when it is told not to
// send whole threads along.
QString postsPath(const QString &channelId)
{
    return QStringLiteral("/api/v4/channels/%1/posts?page=0&per_page=%2&skipFetchThreads=true")
        .arg(channelId)
        .arg(PageSize);
}

// Every message since the given time (ms), not limited to a page.
QString sincePath(const QString &channelId, qint64 since)
{
    return QStringLiteral("/api/v4/channels/%1/posts?since=%2&skipFetchThreads=true")
        .arg(channelId)
        .arg(since);
}

// The messages just "before" or "after" another one.
QString aroundPath(const Post &post, const QString &side)
{
    return QStringLiteral("/api/v4/channels/%1/posts?%2=%3&page=0&per_page=%4&skipFetchThreads=true")
        .arg(post.channelId, side, post.id)
        .arg(PageSize);
}

QString postPath(const QString &postId)
{
    return CreatePostPath + QLatin1Char('/') + postId;
}

QString threadPath(const QString &rootId)
{
    return postPath(rootId) + QStringLiteral("/thread");
}

qint64 latestUpdate(const QVector<Post> &posts)
{
    qint64 latest = 0;
    for (const Post &post : posts)
        latest = qMax(latest, post.updatedAt);
    return latest;
}

bool misses(const QVector<Post> &posts, const QString &postId)
{
    return !postId.isEmpty()
           && std::none_of(posts.cbegin(), posts.cend(),
                           [&postId](const Post &post) { return post.id == postId; });
}

QJsonObject postBody(const QString &channelId, const QString &message, const QStringList &fileIds,
                     const QString &rootId, const QString &priority)
{
    QJsonObject body;
    body.insert(QStringLiteral("channel_id"), channelId);
    body.insert(QStringLiteral("message"), message);
    if (!fileIds.isEmpty())
        body.insert(QStringLiteral("file_ids"), QJsonArray::fromStringList(fileIds));
    if (!rootId.isEmpty())
        body.insert(QStringLiteral("root_id"), rootId);
    if (!priority.isEmpty())
        body.insert(QStringLiteral("metadata"),
                    QJsonObject{{QStringLiteral("priority"),
                                 PostPriority::changed(QJsonObject(), priority)}});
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
    case AuthorIdRole: return post.userId;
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
    case MessageRole: return post.message;
    case EditedRole: return post.edited;
    case PriorityRole: return post.priority;
    case AgentRole: return post.agent;
    case AskedRole: return post.agent && !m_userId.isEmpty() && post.requesterId == m_userId;
    case RegenerableRole: return post.regenerable;
    case ReminderRole: return reminderFor(post);
    case ReplyCountRole: return post.rootId.isEmpty() ? post.replyCount : 0;
    case MessageAttachmentsRole: return messageAttachmentsOf(post);
    case CallRole: return post.call;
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
        {MessageRole, "message"},
        {EditedRole, "edited"},
        {PriorityRole, "priority"},
        {ReplyCountRole, "replyCount"},
        {AgentRole, "agent"},
        {AskedRole, "asked"},
        {RegenerableRole, "regenerable"},
        {ReminderRole, "reminder"},
        {AuthorIdRole, "authorId"},
        {MessageAttachmentsRole, "messageAttachments"},
        {CallRole, "call"},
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

bool PostsModel::excerpt() const
{
    return m_excerpt;
}

bool PostsModel::hasOlder() const
{
    return m_hasOlder;
}

bool PostsModel::loadingOlder() const
{
    return m_loadingOlder;
}

void PostsModel::setUserId(const QString &userId)
{
    m_userId = userId;
}

void PostsModel::load(const QString &channelId, const QString &focusPostId, double focusAt)
{
    clear();
    m_channelId = channelId;
    m_focusPostId = focusPostId;
    m_focusAt = static_cast<qint64>(focusAt);
    fetch(postsPath(channelId));
}

void PostsModel::loadThread(const QString &channelId, const QString &rootId,
                            const QString &focusPostId)
{
    clear();
    m_channelId = channelId;
    m_threadId = rootId;
    m_focusPostId = focusPostId;
    fetch(threadPath(rootId));
}

void PostsModel::startThread(const QString &channelId)
{
    clear();
    m_channelId = channelId;
    m_newThread = true;
}

Post PostsModel::latest() const
{
    return m_posts.value(0);
}

// With copies: loading clears the members first.
void PostsModel::reload()
{
    if (m_newThread)
        return;
    if (m_threadId.isEmpty())
        load(QString(m_channelId));
    else
        loadThread(QString(m_channelId), QString(m_threadId));
}

void PostsModel::loadOlder()
{
    if (m_busy || m_loadingOlder || !m_hasOlder || m_posts.isEmpty())
        return;
    setOlder(true, true);
    const int request = m_request;
    m_api->get(aroundPath(m_posts.last(), QStringLiteral("before")),
               [this, request](const ApiResponse &response) {
                   if (request == m_request)
                       onOlder(response, request);
               });
}

// Without an answer they can be asked for again.
void PostsModel::onOlder(const ApiResponse &response, int request)
{
    if (!response.ok()) {
        setOlder(true, false);
        return;
    }
    const QJsonObject object = response.json.object();
    const bool more = Post::allFromJson(object).size() >= PageSize;
    const QVector<Post> posts = Post::listFromJson(object);
    m_users->resolve(authorIds(posts), [this, posts, more, request]() {
        if (request != m_request)
            return;
        setOlder(more, false);
        append(posts);
    });
}

// After the oldest one, which may no longer start its group or day.
void PostsModel::append(const QVector<Post> &posts)
{
    QVector<Post> older;
    std::copy_if(posts.cbegin(), posts.cend(), std::back_inserter(older),
                 [this](const Post &post) { return rowOfPost(post.id) < 0; });
    if (older.isEmpty())
        return;
    const int first = m_posts.size();
    beginInsertRows(QModelIndex(), first, first + older.size() - 1);
    m_posts += older;
    endInsertRows();
    if (first > 0) {
        emit dataChanged(index(first - 1), index(first - 1), {GroupStartRole, DayStartRole});
        emit dataChanged(index(0), index(first - 1), {ReplyToRole});
    }
    emit countChanged();
}

void PostsModel::fetch(const QString &path)
{
    setBusy(true);
    const int request = m_request;
    m_api->get(path, [this, request](const ApiResponse &response) {
        onPostsReply(response, request);
    });
}

// Not in the latest page: first everything since the message, then only
// what is around it.
void PostsModel::findFocus()
{
    if (m_focusAt > 0) {
        fetch(sincePath(m_channelId, m_focusAt - 1));
        m_focusAt = 0;
        return;
    }
    fetchFocus();
}

// When the message is gone, the chat opens at its latest messages.
void PostsModel::fetchFocus()
{
    const int request = m_request;
    m_api->get(postPath(m_focusPostId), [this, request](const ApiResponse &response) {
        if (request != m_request)
            return;
        const Post focus = Post::fromJson(response.json.object());
        if (response.ok() && focus.channelId == m_channelId) {
            fetchAround(focus, request);
            return;
        }
        m_focusPostId.clear();
        fetch(postsPath(m_channelId));
    });
}

void PostsModel::fetchAround(const Post &focus, int request)
{
    auto posts = std::make_shared<QVector<Post>>(1, focus);
    auto waiting = std::make_shared<int>(2);
    for (const QString &side : {QStringLiteral("before"), QStringLiteral("after")}) {
        m_api->get(aroundPath(focus, side), [=](const ApiResponse &response) {
            if (request != m_request)
                return;
            const QVector<Post> found = Post::listFromJson(response.json.object());
            *posts += found;
            if (side == QLatin1String("after"))
                setExcerpt(!response.ok() || found.size() >= PageSize);
            else
                setOlder(true, false);
            if (--*waiting > 0)
                return;
            std::sort(posts->begin(), posts->end(), newerThan);
            show(*posts, request);
        });
    }
}

void PostsModel::showFocus()
{
    const int row = m_focusPostId.isEmpty() ? -1 : rowOfPost(m_focusPostId);
    m_focusPostId.clear();
    if (row >= 0)
        emit focusFound(row);
}

void PostsModel::send(const QString &message, const QStringList &fileIds, const QString &rootId,
                      const QString &priority)
{
    if (m_sending || m_channelId.isEmpty() || (message.trimmed().isEmpty() && fileIds.isEmpty()))
        return;
    setSending(true);
    setErrorText(QString());
    const QJsonObject body = postBody(m_channelId, message, fileIds, rootId, priority);
    const int request = m_request;
    const QString channelId = m_channelId;
    m_api->post(CreatePostPath, body,
                [this, request, channelId, rootId](const ApiResponse &response) {
                    if (response.ok())
                        emit posted(channelId, rootId);
                    onSendReply(response, request);
                });
}

void PostsModel::addReaction(const QString &postId, const QString &emojiName)
{
    const int row = rowOfPost(postId);
    if (row >= 0 && !hasOwnReaction(row, emojiName)) {
        setOwnReaction(row, emojiName, true);
        sendReaction(postId, emojiName, true);
    }
}

QVariantList PostsModel::reactionUsers(const QString &postId) const
{
    const int row = rowOfPost(postId);
    QVariantList list;
    if (row < 0)
        return list;
    for (const PostReaction &reaction : m_posts.at(row).reactions)
        list.append(QVariantMap{{QStringLiteral("emojiName"), reaction.emojiName},
                                {QStringLiteral("userId"), reaction.userId}});
    return list;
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

QString PostsModel::permalink(const QString &postId) const
{
    return ServerUrl::endpoint(m_api->server(), QStringLiteral("/_redirect/pl/") + postId)
        .toString();
}

QVariantMap PostsModel::summary(const QString &postId) const
{
    const int row = rowOfPost(postId);
    if (row < 0)
        return QVariantMap();
    const Post &post = m_posts.at(row);
    return {{QStringLiteral("author"), author(post)}, {QStringLiteral("snippet"), post.snippet()}};
}

void PostsModel::edit(const QString &postId, const QString &message)
{
    const int request = m_request;
    const QJsonObject patch{{QStringLiteral("id"), postId}, {QStringLiteral("message"), message}};
    m_api->put(postPath(postId) + QStringLiteral("/patch"), patch,
               [this, postId, request](const ApiResponse &response) {
                   if (request != m_request)
                       return;
                   if (!response.ok()) {
                       emit editFailed(response.error.message);
                       return;
                   }
                   showEdit(Post::fromJson(response.json.object()));
                   emit edited(postId);
               });
}

void PostsModel::showEdit(const Post &post)
{
    const int row = rowOfPost(post.id);
    if (row < 0)
        return;
    m_posts[row].message = post.message;
    m_posts[row].html = post.html;
    m_posts[row].edited = post.edited;
    m_posts[row].files = post.files;
    m_posts[row].regenerable = post.regenerable;
    m_posts[row].conversationId = post.conversationId;
    m_posts[row].messageAttachments = post.messageAttachments;
    m_posts[row].call = post.call;
    emit dataChanged(index(row), index(row),
                     {MessageRole, HtmlRole, SnippetRole, EditedRole, FilesRole,
                      MessageAttachmentsRole, CallRole});
    emit dataChanged(index(0), index(m_posts.size() - 1), {ReplyToRole});
}

void PostsModel::remove(const QString &postId)
{
    m_api->deleteResource(postPath(postId), [this, postId](const ApiResponse &response) {
        if (!response.ok()) {
            emit actionFailed(tr("Could not delete the message: %1").arg(response.error.message));
            return;
        }
        removeRows(postId);
        emit removed(postId);
    });
}

// The server deletes the replies too.
bool PostsModel::removeRows(const QString &postId)
{
    const int before = m_posts.size();
    for (int row = before - 1; row >= 0; --row) {
        if (m_posts.at(row).id != postId && m_posts.at(row).rootId != postId)
            continue;
        const Post post = m_posts.at(row);
        beginRemoveRows(QModelIndex(), row, row);
        m_posts.remove(row);
        endRemoveRows();
        countReply(post, -1);
    }
    if (m_posts.size() == before)
        return false;
    emit countChanged();
    if (!m_posts.isEmpty())
        emit dataChanged(index(0), index(m_posts.size() - 1),
                         {DayStartRole, GroupStartRole, GroupEndRole});
    return true;
}

// Only a thread's first message takes others with it.
bool PostsModel::hasReplies(const QString &postId) const
{
    const int row = rowOfPost(postId);
    if (row < 0 || !m_posts.at(row).rootId.isEmpty())
        return false;
    return m_posts.at(row).replyCount > 0
           || std::any_of(m_posts.cbegin(), m_posts.cend(),
                          [&](const Post &post) { return post.rootId == postId; });
}

// Replies count as messages of the chat here, so the server must count
// them too (collapsed_threads_supported).
void PostsModel::markUnread(const QString &postId)
{
    const QString path = QStringLiteral("/api/v4/users/me/posts/%1/set_unread").arg(postId);
    const QJsonObject body{{QStringLiteral("collapsed_threads_supported"), false}};
    m_api->post(path, body, [this](const ApiResponse &response) {
        if (response.ok())
            emit markedUnread();
        else
            emit actionFailed(tr("Could not mark as unread: %1").arg(response.error.message));
    });
}

void PostsModel::clear()
{
    ++m_request;
    setExcerpt(false);
    m_outdated = false;
    m_completeTo = 0;
    setOlder(false, false);
    m_channelId.clear();
    m_threadId.clear();
    m_newThread = false;
    m_focusPostId.clear();
    m_focusAt = 0;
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
    const QJsonObject object = response.json.object();
    if (!m_threadId.isEmpty()) {
        show(Post::threadFromJson(object), request);
        return;
    }
    const QVector<Post> posts = Post::listFromJson(object);
    if (misses(posts, m_focusPostId)) {
        findFocus();
        return;
    }
    setOlder(Post::allFromJson(object).size() >= PageSize, false);
    show(posts, request);
}

void PostsModel::show(const QVector<Post> &posts, int request)
{
    m_users->resolve(authorIds(posts), [this, posts, request]() {
        if (request != m_request)
            return;
        setPosts(posts);
        m_completeTo = latestUpdate(posts);
        setBusy(false);
        showFocus();
        if (m_outdated)
            catchUp();
        m_outdated = false;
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

// An excerpt does not reach to the new message: show the latest instead.
void PostsModel::showNewPost(const ApiResponse &response, int request)
{
    if (m_excerpt) {
        reload();
        return;
    }
    const Post post = Post::fromJson(response.json.object());
    const bool first = m_newThread;
    if (first) {
        m_newThread = false;
        m_threadId = post.id;
        emit threadStarted(post.id);
    }
    m_users->resolve(QStringList(post.userId), [this, post, request, first]() {
        if (request != m_request)
            return;
        if (rowOfPost(post.id) < 0)
            insert(post);
        if (first) // a reply may have been faster
            catchUp();
    });
}

QVariant PostsModel::reminderFor(const Post &post)
{
    if (!post.reminder.isValid())
        return QVariant();
    return QVariantMap{{QStringLiteral("agent"), post.reminder.agent},
                       {QStringLiteral("agentName"), post.reminder.agentName},
                       {QStringLiteral("targetId"), post.reminder.targetId}};
}

// For QML: id, name, size, kind, viewer, image / video, width / height, and the
// addresses of the thumbnail, the preview and the file itself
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
        map.insert(QStringLiteral("size"), static_cast<double>(file.size));
        map.insert(QStringLiteral("kind"), file.kind());
        map.insert(QStringLiteral("viewer"), file.viewer());
        map.insert(QStringLiteral("image"), file.isImage() || file.mimeType.isEmpty());
        map.insert(QStringLiteral("video"), file.isVideo());
        map.insert(QStringLiteral("thumbnail"), base + file.id + QStringLiteral("/thumbnail"));
        map.insert(QStringLiteral("preview"), base + file.id + QStringLiteral("/preview"));
        map.insert(QStringLiteral("original"), base + file.id);
        map.insert(QStringLiteral("width"), file.width);
        map.insert(QStringLiteral("height"), file.height);
        files.append(map);
    }
    return files;
}

void PostsModel::insert(const Post &post)
{
    const auto it = std::find_if(m_posts.cbegin(), m_posts.cend(), [&post](const Post &other) {
        return !newerThan(other, post);
    });
    const int row = static_cast<int>(it - m_posts.cbegin());
    beginInsertRows(QModelIndex(), row, row);
    m_posts.insert(row, post);
    endInsertRows();
    emit countChanged();
    // The neighbours may no longer start or end their group or day.
    const int last = qMin(row + 1, m_posts.size() - 1);
    emit dataChanged(index(qMax(row - 1, 0)), index(last),
                     {GroupStartRole, GroupEndRole, DayStartRole});
    countReply(post, 1);
}

// The first message tells how many replies there are; what only the user
// sees (a command's answer, a reminder) is none.
void PostsModel::countReply(const Post &reply, int change)
{
    const bool counts = !reply.rootId.isEmpty() && !reply.ephemeral && !reply.reminder.isValid();
    const int row = counts ? rowOfPost(reply.rootId) : -1;
    if (row < 0)
        return;
    m_posts[row].replyCount = qMax(0, m_posts.at(row).replyCount + change);
    emit dataChanged(index(row), index(row), {ReplyCountRole});
}

bool PostsModel::belongsHere(const Post &post) const
{
    return post.channelId == m_channelId && !m_newThread
           && (m_threadId.isEmpty() || post.id == m_threadId || post.rootId == m_threadId);
}

void PostsModel::takeEvent(const QString &event, const QJsonObject &object)
{
    const Post post = Post::fromJson(object);
    if (post.id.isEmpty() || !belongsHere(post))
        return;
    if (m_busy || loadFailed()) {
        catchUp();
        return;
    }
    if (event == QLatin1String("post_edited"))
        showEdit(post);
    else if (event == QLatin1String("posted") && !m_excerpt)
        receive({post});
    else if (event == QLatin1String("ephemeral") && !m_excerpt)
        receive({post});
    else if (event == QLatin1String("post_deleted") && removeRows(post.id))
        emit removed(post.id);
}

bool PostsModel::loadFailed() const
{
    return m_posts.isEmpty() && !m_errorText.isEmpty();
}

void PostsModel::catchUp()
{
    if (m_channelId.isEmpty() || m_newThread || m_excerpt)
        return;
    if (m_busy) {
        m_outdated = true;
        return;
    }
    if (loadFailed()) {
        reload();
        return;
    }
    if (!m_threadId.isEmpty()) {
        catchUpThread();
        return;
    }
    const int request = m_request;
    m_api->get(sincePath(m_channelId, qMax<qint64>(0, m_completeTo - 1)),
               [this, request](const ApiResponse &response) {
                   if (request == m_request && response.ok())
                       onMissed(response);
               });
}

// A full answer may lack some: start again from the latest messages.
void PostsModel::onMissed(const ApiResponse &response)
{
    const QVector<Post> posts = Post::allFromJson(response.json.object());
    if (posts.size() >= MaxSince) {
        reload();
        return;
    }
    m_completeTo = qMax(m_completeTo, latestUpdate(posts));
    receive(posts);
}

// The whole thread again: what changed in the chat since its last reply can
// be far more.
void PostsModel::catchUpThread()
{
    const int request = m_request;
    m_api->get(threadPath(m_threadId), [this, request](const ApiResponse &response) {
        if (request != m_request)
            return;
        if (response.ok())
            onThread(response);
        else if (response.status == NotFound && removeRows(QString(m_threadId)))
            emit removed(m_threadId);
    });
}

// What the server does not send is deleted, unless it came after the answer.
void PostsModel::onThread(const ApiResponse &response)
{
    const QVector<Post> posts = Post::threadFromJson(response.json.object());
    if (posts.isEmpty())
        return;
    QStringList gone;
    for (const Post &post : m_posts) {
        if (misses(posts, post.id) && !newerThan(post, posts.first()))
            gone.append(post.id);
    }
    for (const QString &id : gone) {
        if (removeRows(id))
            emit removed(id);
    }
    receive(posts);
}

void PostsModel::receive(const QVector<Post> &posts)
{
    const int request = m_request;
    m_users->resolve(authorIds(posts), [this, posts, request]() {
        if (request != m_request)
            return;
        int news = 0;
        for (const Post &post : posts)
            news += merge(post) ? 1 : 0;
        if (news > 0)
            emit arrived();
    });
}

// Messages older than those shown, which were only changed, are left out.
bool PostsModel::merge(const Post &post)
{
    if (post.deleted) {
        if (removeRows(post.id))
            emit removed(post.id);
        return false;
    }
    const int row = rowOfPost(post.id);
    if (row < 0) {
        if (!m_posts.isEmpty() && newerThan(m_posts.last(), post))
            return false;
        insert(post);
        return post.userId != m_userId;
    }
    if (m_posts.at(row).updatedAt < post.updatedAt) {
        m_posts[row] = post;
        emit dataChanged(index(row), index(row));
    }
    return false;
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

void PostsModel::setExcerpt(bool excerpt)
{
    if (m_excerpt == excerpt)
        return;
    m_excerpt = excerpt;
    emit excerptChanged();
}

void PostsModel::setOlder(bool hasOlder, bool loading)
{
    if (m_hasOlder == hasOlder && m_loadingOlder == loading)
        return;
    m_hasOlder = hasOlder;
    m_loadingOlder = loading;
    emit olderChanged();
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
    setReaction(row, {emojiName, m_userId, QDateTime::currentMSecsSinceEpoch()}, on);
}

// One reaction per person and emoji: adding one that is there changes nothing.
void PostsModel::setReaction(int row, const PostReaction &reaction, bool on)
{
    QVector<PostReaction> &reactions = m_posts[row].reactions;
    auto same = [&](const PostReaction &r) {
        return r.emojiName == reaction.emojiName && r.userId == reaction.userId;
    };
    const bool there = std::any_of(reactions.cbegin(), reactions.cend(), same);
    if (on == there)
        return;
    if (on)
        reactions.append(reaction);
    else
        reactions.erase(std::remove_if(reactions.begin(), reactions.end(), same), reactions.end());
    emit dataChanged(index(row), index(row), {ReactionsRole});
}

void PostsModel::takeReaction(bool added, const QJsonObject &reaction)
{
    const int row = rowOfPost(reaction.value(QStringLiteral("post_id")).toString());
    const QString emojiName = reaction.value(QStringLiteral("emoji_name")).toString();
    const QString userId = reaction.value(QStringLiteral("user_id")).toString();
    if (row < 0 || emojiName.isEmpty() || userId.isEmpty())
        return;
    const qint64 at = qint64(reaction.value(QStringLiteral("create_at")).toDouble());
    setReaction(row, {emojiName, userId, at}, added);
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
