// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// An unsent message as Mattermost keeps it for all of the user's devices
// (/api/v4/drafts): at most one per channel and one per thread in it.

#ifndef FJORDTALK_DRAFT_H
#define FJORDTALK_DRAFT_H

#include "core/Post.h"

#include <QJsonObject>
#include <QString>
#include <QVector>

struct Draft
{
    QString channelId;
    QString rootId;  // the thread's first post; empty: the channel itself
    QString message; // Markdown
    QVector<PostFile> files;
    QString priority; // see PostPriority; of a channel's draft only
    qint64 updatedAt = 0; // by the server's clock; 0: never saved there
    // As received: what FjordTalk does not show (props, the rest of the
    // priority) is sent back as it was, since saving a draft replaces all of it.
    QJsonObject source;

    static Draft fromJson(const QJsonObject &object);
    // The body for saving it on the server.
    QJsonObject toJson() const;
    // toJson() with the files' names and the time, for keeping it on the
    // phone; fromJson() reads it back.
    QJsonObject toLocalJson() const;

    // Mattermost keeps no draft without text, also when it has files.
    bool isEmpty() const;
    // Nothing of it is left for the next draft in the same place.
    void clear();
    bool sameContent(const Draft &other) const;
    // The start of the text on one line, for the chat list.
    QString preview() const;
};

#endif // FJORDTALK_DRAFT_H
