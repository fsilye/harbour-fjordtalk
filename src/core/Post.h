// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// A Mattermost post (chat message) as returned by
// /api/v4/channels/{id}/posts and POST /api/v4/posts.

#ifndef FJORDTALK_POST_H
#define FJORDTALK_POST_H

#include "MessageAttachment.h"

#include <QDateTime>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <QVector>

// A file attached to a post (metadata.files, or only its id from file_ids
// on servers that send no metadata).
struct PostFile
{
    QString id;
    QString name;
    QString mimeType;
    qint64 size = 0; // in bytes; 0 when unknown
    int width = 0;   // pictures: in pixels; 0 when unknown
    int height = 0;

    bool isImage() const { return mimeType.startsWith(QLatin1String("image/")); }
    bool isVideo() const { return mimeType.startsWith(QLatin1String("video/")); }
    // What kind of file it is, for its icon: "image", "video", "audio",
    // "pdf", "text" (plain text, Markdown), "document", "spreadsheet",
    // "presentation", "archive", "rpm", "apk" or "other"; from the name's extension,
    // else from the MIME type.
    QString kind() const;

    // How the app can show it: "pdf", "markdown" or empty.
    QString viewer() const;

    // The files of a post or draft: metadata.files when the server sends
    // them, else just the file_ids.
    static QVector<PostFile> listFromJson(const QJsonObject &object);
};

// One emoji reaction of one user (metadata.reactions).
struct PostReaction
{
    QString emojiName;
    QString userId;
    qint64 createAt = 0;
};

// The reminder the server shows only to the user who answered an agent in a
// thread without mentioning it. The agent can still be brought in.
struct AgentReminder
{
    QString agent;     // its username
    QString agentName; // display name; may be empty
    QString targetId;  // the user's reply
    bool isValid() const { return !agent.isEmpty() && !targetId.isEmpty(); }
};

struct Post
{
    QString id;
    QString channelId;
    QString userId;
    QString rootId;  // the thread's first post when this is a reply
    QString message; // Markdown, as written
    QString html;    // message as Qt StyledText, see Markdown::toStyledText
    QDateTime createdAt;
    qint64 updatedAt = 0; // ms; also when it got a reaction or was deleted
    bool system = false; // "user joined the channel" and the like
    bool ephemeral = false; // only the user sees it (a command's answer, a reminder)
    bool deleted = false;
    bool edited = false; // the text was changed after it was sent
    QString priority;    // see PostPriority
    int replyCount = 0;  // in its thread
    bool agent = false;  // an AI agent's answer, see AgentAnswers
    bool regenerable = false;   // the agent can write it anew
    QString conversationId;     // with the agent; empty on older servers
    QString requesterId;        // who asked the agent for this answer
    AgentReminder reminder;     // when this is one; only the user sees it
    QVector<PostFile> files;
    QVector<PostReaction> reactions; // oldest first
    QVector<MessageAttachment> messageAttachments; // from integrations (polls)
    // A Mattermost Calls post ("custom_calls"): { title, startAt, endAt (ms;
    // 0 while it goes on), status ("calling", "ended", "no_answer",
    // "canceled_by_caller", "declined", "failed" or empty), participants
    // (user ids) }. Empty for other posts.
    QVariantMap call;

    // The first characters of the message on one line, for "replying to";
    // without a message, the first message attachment's summary.
    QString snippet() const;

    static Post fromJson(const QJsonObject &object);
    // A post list ({order, posts}) as posts, newest first.
    static QVector<Post> allFromJson(const QJsonObject &object);
    // The same without deleted ones.
    static QVector<Post> listFromJson(const QJsonObject &object);
    // A thread (/posts/{id}/thread), newest first, whatever "order" says.
    static QVector<Post> threadFromJson(const QJsonObject &object);
};

// Newest first, as in a channel.
bool newerThan(const Post &a, const Post &b);

// The distinct authors of the posts.
QStringList authorIds(const QVector<Post> &posts);

#endif // FJORDTALK_POST_H
