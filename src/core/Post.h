// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// A Mattermost post (chat message) as returned by
// /api/v4/channels/{id}/posts and POST /api/v4/posts.

#ifndef FJORDTALK_POST_H
#define FJORDTALK_POST_H

#include <QDateTime>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVector>

struct Post
{
    QString id;
    QString userId;
    QString message; // Markdown, as written
    QString html;    // message as Qt StyledText, see Markdown::toStyledText
    QDateTime createdAt;
    bool system = false; // "user joined the channel" and the like
    bool deleted = false;

    static Post fromJson(const QJsonObject &object);
    // A post list ({order, posts}) as posts, newest first, without deleted ones.
    static QVector<Post> listFromJson(const QJsonObject &object);
};

// The distinct authors of the posts.
QStringList authorIds(const QVector<Post> &posts);

#endif // FJORDTALK_POST_H
