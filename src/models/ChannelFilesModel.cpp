// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ChannelFilesModel.h"
#include "core/Post.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QStringList>

ChannelFilesModel::ChannelFilesModel(ApiClient *api, UserDirectory *users, QObject *parent)
    : QAbstractListModel(parent)
    , m_api(api)
    , m_users(users)
{
}

int ChannelFilesModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_files.size();
}

QVariant ChannelFilesModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_files.size())
        return QVariant();
    const SharedFile &file = m_files.at(index.row());
    switch (role) {
    case FileIdRole: return file.id;
    case NameRole: return file.name;
    case KindRole: return file.kind;
    case AuthorRole: return m_users->username(file.userId);
    case CreatedAtRole: return file.createdAt;
    case PostIdRole: return file.postId;
    case PostAtRole: return static_cast<double>(file.createdAt.toMSecsSinceEpoch());
    default: return QVariant();
    }
}

QHash<int, QByteArray> ChannelFilesModel::roleNames() const
{
    return {
        {FileIdRole, "fileId"},
        {NameRole, "name"},
        {KindRole, "kind"},
        {AuthorRole, "author"},
        {CreatedAtRole, "createdAt"},
        {PostIdRole, "postId"},
        {PostAtRole, "postAt"},
    };
}

bool ChannelFilesModel::busy() const
{
    return m_busy;
}

void ChannelFilesModel::load(const QString &channelId)
{
    clear();
    m_channelId = channelId;
    setBusy(true);
    fetchPage(0, m_request);
}

void ChannelFilesModel::clear()
{
    ++m_request;
    m_channelId.clear();
    m_incoming.clear();
    setBusy(false);
    beginResetModel();
    m_files.clear();
    endResetModel();
    emit countChanged();
}

void ChannelFilesModel::fetchPage(int page, int request)
{
    const QString path = QStringLiteral("/api/v4/channels/%1/posts?page=%2&per_page=%3")
                             .arg(m_channelId)
                             .arg(page)
                             .arg(PageSize);
    m_api->get(path, [this, page, request](const ApiResponse &response) {
        onPage(response, page, request);
    });
}

// Files without a name (servers that send only file ids) are left out.
void ChannelFilesModel::onPage(const ApiResponse &response, int page, int request)
{
    if (request != m_request)
        return;
    if (!response.ok()) {
        show(request);
        return;
    }
    const QJsonObject list = response.json.object();
    for (const Post &post : Post::listFromJson(list)) {
        for (const PostFile &file : post.files) {
            if (!file.name.isEmpty() && m_incoming.size() < MaxFiles)
                m_incoming.append({file.id, file.name, file.kind(), post.userId, post.id,
                                   post.createdAt});
        }
    }
    const bool more = list.value(QStringLiteral("order")).toArray().size() == PageSize;
    if (more && page + 1 < MaxPages && m_incoming.size() < MaxFiles)
        fetchPage(page + 1, request);
    else
        show(request);
}

void ChannelFilesModel::show(int request)
{
    QStringList authors;
    for (const SharedFile &file : m_incoming)
        authors.append(file.userId);
    authors.removeDuplicates();
    m_users->resolve(authors, [this, request]() {
        if (request != m_request)
            return;
        beginResetModel();
        m_files = m_incoming;
        endResetModel();
        m_incoming.clear();
        emit countChanged();
        setBusy(false);
    });
}

void ChannelFilesModel::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}
