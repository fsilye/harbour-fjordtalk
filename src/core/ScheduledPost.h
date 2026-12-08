// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// A message the server sends later (/api/v4/posts/schedule, from Mattermost
// 10.3). The error codes follow Mattermost Mobile (app/utils/scheduled_post,
// Copyright (c) 2015-present Mattermost, Inc., Apache-2.0).

#ifndef FJORDTALK_SCHEDULEDPOST_H
#define FJORDTALK_SCHEDULEDPOST_H

#include "core/Post.h"

#include <QCoreApplication>
#include <QJsonObject>
#include <QString>
#include <QVector>

struct ScheduledPost
{
    Q_DECLARE_TR_FUNCTIONS(ScheduledPost)

public:
    QString id;
    QString channelId;
    QString message; // Markdown
    QVector<PostFile> files;
    qint64 scheduledAt = 0; // ms since the epoch
    QString errorCode;      // why the server could not send it
    bool weekly = false;

    static ScheduledPost fromJson(const QJsonObject &object);
    // The answer to /posts/scheduled/team/{id}: lists by team id, and one for
    // the direct messages. Soonest first.
    static QVector<ScheduledPost> listFromJson(const QJsonObject &object);

    bool operator==(const ScheduledPost &other) const;

    // "Tomorrow 09:00 · the start of the text", or why it was not sent.
    QString summary() const;

private:
    QString whenText() const;
    QString errorText() const;
    QString contentText() const;
};

#endif // FJORDTALK_SCHEDULEDPOST_H
