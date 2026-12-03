// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Post.h"
#include "Markdown.h"

#include <QJsonArray>

namespace {

QString stringValue(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

qint64 timeValue(const QJsonObject &object, const char *key)
{
    return static_cast<qint64>(object.value(QLatin1String(key)).toDouble());
}

} // namespace

Post Post::fromJson(const QJsonObject &object)
{
    Post post;
    post.id = stringValue(object, "id");
    post.userId = stringValue(object, "user_id");
    post.message = stringValue(object, "message");
    post.html = Markdown::toStyledText(post.message);
    post.createdAt = QDateTime::fromMSecsSinceEpoch(timeValue(object, "create_at"));
    post.system = stringValue(object, "type").startsWith(QLatin1String("system_"));
    post.deleted = timeValue(object, "delete_at") != 0;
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
