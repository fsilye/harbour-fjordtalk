// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Post.h"
#include "Markdown.h"

#include <QHash>
#include <QJsonArray>

#include <algorithm>

namespace {

QString stringValue(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

qint64 timeValue(const QJsonObject &object, const char *key)
{
    return static_cast<qint64>(object.value(QLatin1String(key)).toDouble());
}

PostFile fileFromJson(const QJsonObject &object)
{
    PostFile file;
    file.id = stringValue(object, "id");
    file.name = stringValue(object, "name");
    file.mimeType = stringValue(object, "mime_type");
    return file;
}

// metadata.files when the server sends them, else just the file_ids.
QVector<PostFile> filesFromJson(const QJsonObject &post)
{
    QVector<PostFile> files;
    const QJsonArray infos = post.value(QStringLiteral("metadata")).toObject()
                                 .value(QStringLiteral("files")).toArray();
    for (const QJsonValue &info : infos)
        files.append(fileFromJson(info.toObject()));
    if (!files.isEmpty())
        return files;
    for (const QJsonValue &id : post.value(QStringLiteral("file_ids")).toArray())
        files.append(PostFile{id.toString(), QString(), QString()});
    return files;
}

QVector<PostReaction> reactionsFromJson(const QJsonObject &post)
{
    QVector<PostReaction> reactions;
    const QJsonArray list = post.value(QStringLiteral("metadata")).toObject()
                                .value(QStringLiteral("reactions")).toArray();
    for (const QJsonValue &value : list) {
        const QJsonObject reaction = value.toObject();
        reactions.append({stringValue(reaction, "emoji_name"), stringValue(reaction, "user_id"),
                          timeValue(reaction, "create_at")});
    }
    std::sort(reactions.begin(), reactions.end(),
              [](const PostReaction &a, const PostReaction &b) { return a.createAt < b.createAt; });
    return reactions;
}

} // namespace

QString PostFile::kind() const
{
    static const QHash<QString, QString> byExtension{
        {QStringLiteral("pdf"), QStringLiteral("pdf")},
        {QStringLiteral("md"), QStringLiteral("text")},
        {QStringLiteral("markdown"), QStringLiteral("text")},
        {QStringLiteral("txt"), QStringLiteral("text")},
        {QStringLiteral("log"), QStringLiteral("text")},
        {QStringLiteral("csv"), QStringLiteral("spreadsheet")},
        {QStringLiteral("xls"), QStringLiteral("spreadsheet")},
        {QStringLiteral("xlsx"), QStringLiteral("spreadsheet")},
        {QStringLiteral("ods"), QStringLiteral("spreadsheet")},
        {QStringLiteral("doc"), QStringLiteral("document")},
        {QStringLiteral("docx"), QStringLiteral("document")},
        {QStringLiteral("odt"), QStringLiteral("document")},
        {QStringLiteral("rtf"), QStringLiteral("document")},
        {QStringLiteral("ppt"), QStringLiteral("presentation")},
        {QStringLiteral("pptx"), QStringLiteral("presentation")},
        {QStringLiteral("odp"), QStringLiteral("presentation")},
        {QStringLiteral("zip"), QStringLiteral("archive")},
        {QStringLiteral("gz"), QStringLiteral("archive")},
        {QStringLiteral("tar"), QStringLiteral("archive")},
        {QStringLiteral("7z"), QStringLiteral("archive")},
    };
    const QString extension = name.section(QLatin1Char('.'), -1).toLower();
    if (name.contains(QLatin1Char('.')) && byExtension.contains(extension))
        return byExtension.value(extension);
    if (isImage())
        return QStringLiteral("image");
    if (isVideo())
        return QStringLiteral("video");
    if (mimeType.startsWith(QLatin1String("audio/")))
        return QStringLiteral("audio");
    if (mimeType.startsWith(QLatin1String("text/")))
        return QStringLiteral("text");
    return QStringLiteral("other");
}

QString Post::snippet() const
{
    const int MaxLength = 80;
    QString line = message.simplified();
    return line.size() > MaxLength ? line.left(MaxLength - 1) + QChar(0x2026) : line;
}

Post Post::fromJson(const QJsonObject &object)
{
    Post post;
    post.id = stringValue(object, "id");
    post.userId = stringValue(object, "user_id");
    post.rootId = stringValue(object, "root_id");
    post.message = stringValue(object, "message");
    post.html = Markdown::toStyledText(post.message);
    post.createdAt = QDateTime::fromMSecsSinceEpoch(timeValue(object, "create_at"));
    post.system = stringValue(object, "type").startsWith(QLatin1String("system_"));
    post.deleted = timeValue(object, "delete_at") != 0;
    post.files = filesFromJson(object);
    post.reactions = reactionsFromJson(object);
    return post;
}

QVector<Post> Post::listFromJson(const QJsonObject &object)
{
    const QJsonArray order = object.value(QStringLiteral("order")).toArray();
    const QJsonObject byId = object.value(QStringLiteral("posts")).toObject();
    QVector<Post> posts;
    posts.reserve(order.size());
    for (const QJsonValue &id : order) {
        const Post post = fromJson(byId.value(id.toString()).toObject());
        if (!post.deleted && !post.id.isEmpty())
            posts.append(post);
    }
    return posts;
}

QStringList authorIds(const QVector<Post> &posts)
{
    QStringList ids;
    for (const Post &post : posts)
        ids.append(post.userId);
    ids.removeDuplicates();
    return ids;
}
