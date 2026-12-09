// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_ALERT_H
#define FJORDTALK_ALERT_H

#include <QJsonObject>
#include <QString>
#include <QStringList>

// A message the user may want a notification about.
struct Alert
{
    // Why: in a direct or group message, the user is mentioned, @all, @here
    // or @channel, one of the user's keywords; and as the user's push
    // settings in Mattermost say: any message in a chat set to all messages,
    // a reply in a thread the user follows.
    enum Kind { Direct, Personal, Everyone, Keyword, Activity, Reply };

    Kind kind = Personal;
    QString postId;
    QString rootId; // the thread's first post when this is a reply
    QString channelId;
    QString channelName; // of a direct message: the author
    QString channelType; // see Channel
    QString authorId;
    QString author;
    QString text;         // the first words; empty for only files
    bool answering = false; // an AI agent has begun to write
    qint64 createdAt = 0; // ms

    static Alert fromPost(const QJsonObject &post);

    // Takes the place; kind is then Direct or not yet known.
    void setChannel(const QString &name, const QString &type);
    bool isDirect() const;
    // What the message mentions. False when it has none of the words: the
    // kind is then Personal, for what only the server knows, such as a
    // mention of a group.
    bool findKind(const QString &message, const QString &username, const QStringList &keywords);
};

#endif // FJORDTALK_ALERT_H
