// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Draft.h"
#include "PostPriority.h"

#include <QJsonArray>

#include <algorithm>

namespace {

constexpr int PreviewLength = 120;

QJsonArray fileIds(const QVector<PostFile> &files)
{
    QJsonArray ids;
    for (const PostFile &file : files)
        ids.append(file.id);
    return ids;
}

QJsonArray fileInfos(const QVector<PostFile> &files)
{
    QJsonArray infos;
    for (const PostFile &file : files)
        infos.append(QJsonObject{{QStringLiteral("id"), file.id},
                                 {QStringLiteral("name"), file.name},
                                 {QStringLiteral("mime_type"), file.mimeType}});
    return infos;
}

} // namespace

Draft Draft::fromJson(const QJsonObject &object)
{
    Draft draft;
    draft.channelId = object.value(QStringLiteral("channel_id")).toString();
    draft.rootId = object.value(QStringLiteral("root_id")).toString();
    draft.message = object.value(QStringLiteral("message")).toString();
    draft.files = PostFile::listFromJson(object);
    draft.priority = PostPriority::read(object);
    draft.updatedAt = qint64(object.value(QStringLiteral("update_at")).toDouble());
    draft.source = object;
    return draft;
}

QJsonObject Draft::toJson() const
{
    QJsonObject object = source;
    object.remove(QStringLiteral("metadata"));
    object.remove(QStringLiteral("update_at"));
    object.insert(QStringLiteral("channel_id"), channelId);
    object.insert(QStringLiteral("root_id"), rootId);
    object.insert(QStringLiteral("message"), message);
    object.insert(QStringLiteral("file_ids"), fileIds(files));
    if (priority != PostPriority::read(source))
        object.insert(QStringLiteral("priority"), PostPriority::changed(source, priority));
    return object;
}

QJsonObject Draft::toLocalJson() const
{
    QJsonObject object = toJson();
    object.insert(QStringLiteral("update_at"), double(updatedAt));
    object.insert(QStringLiteral("metadata"),
                  QJsonObject{{QStringLiteral("files"), fileInfos(files)}});
    return object;
}

bool Draft::isEmpty() const
{
    return message.trimmed().isEmpty();
}

void Draft::clear()
{
    message.clear();
    files.clear();
    priority.clear();
    source = QJsonObject();
}

bool Draft::sameContent(const Draft &other) const
{
    return message == other.message && priority == other.priority
           && std::equal(files.cbegin(), files.cend(), other.files.cbegin(), other.files.cend(),
                         [](const PostFile &a, const PostFile &b) { return a.id == b.id; });
}

QString Draft::preview() const
{
    return message.simplified().left(PreviewLength);
}
