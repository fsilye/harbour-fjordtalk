// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Alert.h"
#include "core/Mentions.h"
#include "core/Post.h"

Alert Alert::fromPost(const QJsonObject &object)
{
    const Post post = Post::fromJson(object);
    Alert alert;
    alert.postId = post.id;
    alert.rootId = post.rootId;
    alert.channelId = post.channelId;
    alert.authorId = post.userId;
    // The name a bot or an integration writes under.
    alert.author = object.value(QStringLiteral("props"))
                       .toObject()
                       .value(QStringLiteral("override_username"))
                       .toString();
    alert.text = post.snippet();
    alert.answering = post.agent && post.message.isEmpty();
    alert.createdAt = post.createdAt.toMSecsSinceEpoch();
    return alert;
}

void Alert::setChannel(const QString &name, const QString &type)
{
    channelName = name;
    channelType = type;
    if (isDirect())
        kind = Direct;
}

bool Alert::isDirect() const
{
    return channelType == QLatin1String("D") || channelType == QLatin1String("G");
}

bool Alert::findKind(const QString &message, const QString &username, const QStringList &keywords)
{
    const auto mentions = [&message](const QStringList &words) {
        return !Mentions::find(words, message).isEmpty();
    };
    kind = Personal;
    if (mentions({QStringLiteral("@") + username}))
        return true;
    if (mentions(keywords))
        kind = Keyword;
    else if (mentions(Mentions::everyone()))
        kind = Everyone;
    return kind != Personal;
}
