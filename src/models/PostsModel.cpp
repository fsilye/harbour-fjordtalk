// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "PostsModel.h"
#include "core/Markdown.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QUrl>
#include <QVariantMap>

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
    case FilesRole: return filesFor(post);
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

bool PostsModel::uploading() const
{
    return m_uploading;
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
    setUploading(false);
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

void PostsModel::sendFiles(const QStringList &files)
{
    if (m_uploading || m_channelId.isEmpty() || files.isEmpty())
        return;
    setUploading(true);
    setErrorText(QString());
    uploadNext(files, QStringList(), m_request);
}

// One file at a time; every MaxFilesPerPost files, and at the end, the
// uploaded files are posted.
void PostsModel::uploadNext(QStringList remaining, QStringList fileIds, int request)
{
    if (fileIds.size() == MaxFilesPerPost || (remaining.isEmpty() && !fileIds.isEmpty())) {
        postFiles(fileIds, request);
        fileIds.clear();
    }
    if (remaining.isEmpty()) {
        setUploading(false);
        return;
    }
    const QString file = remaining.takeFirst();
    const QString path = QUrl(file).isLocalFile() ? QUrl(file).toLocalFile() : file;
    m_api->uploadFile(m_channelId, path, [=](const ApiResponse &response) mutable {
        if (request != m_request)
            return;
        if (!response.ok()) {
            setUploading(false);
            setErrorText(tr("Could not send the file: %1").arg(response.error.message));
            return;
        }
        const QJsonArray infos =
            response.json.object().value(QStringLiteral("file_infos")).toArray();
        if (!infos.isEmpty())
            fileIds.append(infos.at(0).toObject().value(QStringLiteral("id")).toString());
        uploadNext(remaining, fileIds, request);
    });
}

void PostsModel::postFiles(const QStringList &fileIds, int request)
{
    QJsonObject body = postBody(m_channelId, QString());
    body.insert(QStringLiteral("file_ids"), QJsonArray::fromStringList(fileIds));
    m_api->post(CreatePostPath, body, [this, request](const ApiResponse &response) {
        if (request != m_request)
            return;
        if (response.ok())
            showNewPost(response, request);
        else
            setErrorText(tr("Could not send the file: %1").arg(response.error.message));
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

void PostsModel::setUploading(bool uploading)
{
    if (m_uploading == uploading)
        return;
    m_uploading = uploading;
    emit uploadingChanged();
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
