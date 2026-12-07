// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "AttachmentQueue.h"
#include "core/ServerUrl.h"
#include "network/ApiClient.h"

#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QMimeDatabase>

#include <algorithm>

namespace {

QString localPath(const QString &file)
{
    const QUrl url(file);
    return url.isLocalFile() ? url.toLocalFile() : file;
}

} // namespace

AttachmentQueue::AttachmentQueue(ApiClient *api, QObject *parent)
    : QAbstractListModel(parent)
    , m_api(api)
{
}

int AttachmentQueue::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_items.size();
}

QVariant AttachmentQueue::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size())
        return QVariant();
    const Item &item = m_items.at(index.row());
    switch (role) {
    case KeyRole: return item.key;
    case NameRole: return item.name;
    case UrlRole: return imageUrl(item);
    case ImageRole: return item.mimeType.startsWith(QLatin1String("image/"));
    case VideoRole: return item.mimeType.startsWith(QLatin1String("video/"));
    case UploadedRole: return !item.fileId.isEmpty();
    case FailedRole: return item.failed;
    default: return QVariant();
    }
}

QHash<int, QByteArray> AttachmentQueue::roleNames() const
{
    return {
        {KeyRole, "key"},         {NameRole, "name"},         {UrlRole, "url"},
        {ImageRole, "image"},     {VideoRole, "video"},       {UploadedRole, "uploaded"},
        {FailedRole, "failed"},
    };
}

bool AttachmentQueue::uploading() const
{
    return m_uploadingKey != 0;
}

bool AttachmentQueue::ready() const
{
    return !uploading() && !fileIds().isEmpty();
}

void AttachmentQueue::reset(const QString &channelId)
{
    clear();
    m_channelId = channelId;
}

void AttachmentQueue::add(const QStringList &files)
{
    const int room = MaxFiles - m_items.size();
    if (files.size() > room)
        emit failed(tr("At most %1 files can go with one message.").arg(MaxFiles));
    const int count = qMax(0, qMin(room, files.size()));
    if (count == 0)
        return;
    beginInsertRows(QModelIndex(), m_items.size(), m_items.size() + count - 1);
    QMimeDatabase mimes;
    for (int i = 0; i < count; ++i) {
        const QString path = localPath(files.at(i));
        m_items.append({m_nextKey++, path, QFileInfo(path).fileName(),
                        mimes.mimeTypeForFile(path).name(), QString()});
    }
    endInsertRows();
    emit countChanged();
    uploadNext();
}

void AttachmentQueue::remove(int key)
{
    const int row = rowOf(key);
    if (row < 0)
        return;
    beginRemoveRows(QModelIndex(), row, row);
    m_items.removeAt(row);
    endRemoveRows();
    emit countChanged();
    emit stateChanged();
}

QStringList AttachmentQueue::fileIds() const
{
    QStringList ids;
    for (const Item &item : m_items) {
        if (!item.fileId.isEmpty())
            ids.append(item.fileId);
    }
    return ids;
}

QVariantList AttachmentQueue::files() const
{
    QVariantList list;
    for (const Item &item : m_items) {
        if (!item.fileId.isEmpty())
            list.append(QVariantMap{{QStringLiteral("id"), item.fileId},
                                    {QStringLiteral("name"), item.name},
                                    {QStringLiteral("mimeType"), item.mimeType}});
    }
    return list;
}

void AttachmentQueue::restore(const QVariantList &files)
{
    ++m_generation;
    m_uploadingKey = 0;
    beginResetModel();
    m_items.clear();
    for (const QVariant &value : files) {
        const QVariantMap file = value.toMap();
        m_items.append({m_nextKey++, QString(), file.value(QStringLiteral("name")).toString(),
                        file.value(QStringLiteral("mimeType")).toString(),
                        file.value(QStringLiteral("id")).toString()});
    }
    endResetModel();
    emit countChanged();
    emit stateChanged();
}

void AttachmentQueue::clear()
{
    restore(QVariantList());
}

// One at a time, in the order they were added.
void AttachmentQueue::uploadNext()
{
    if (uploading() || m_channelId.isEmpty())
        return;
    const auto next = std::find_if(m_items.cbegin(), m_items.cend(), [](const Item &item) {
        return item.fileId.isEmpty() && !item.failed;
    });
    if (next == m_items.cend())
        return;
    const int key = next->key;
    const int generation = m_generation;
    m_uploadingKey = key;
    emit stateChanged();
    m_api->uploadFile(m_channelId, next->path, [this, key, generation](const ApiResponse &r) {
        onUploaded(r, key, generation);
    });
}

void AttachmentQueue::onUploaded(const ApiResponse &response, int key, int generation)
{
    if (generation != m_generation)
        return;
    m_uploadingKey = 0;
    const int row = rowOf(key);
    if (row >= 0) { // it may have been removed meanwhile
        const QJsonArray infos =
            response.json.object().value(QStringLiteral("file_infos")).toArray();
        Item &item = m_items[row];
        item.failed = !response.ok() || infos.isEmpty();
        if (!item.failed)
            item.fileId = infos.at(0).toObject().value(QStringLiteral("id")).toString();
        else
            emit failed(tr("Could not upload %1: %2")
                            .arg(item.name, response.error.message));
        emit dataChanged(index(row), index(row));
    }
    emit stateChanged();
    uploadNext();
}

// The file on the phone, or the server's thumbnail of a restored one.
QUrl AttachmentQueue::imageUrl(const Item &item) const
{
    if (!item.path.isEmpty())
        return QUrl::fromLocalFile(item.path);
    return ServerUrl::endpoint(m_api->server(),
                               QStringLiteral("/api/v4/files/%1/thumbnail").arg(item.fileId));
}

int AttachmentQueue::rowOf(int key) const
{
    for (int row = 0; row < m_items.size(); ++row) {
        if (m_items.at(row).key == key)
            return row;
    }
    return -1;
}
