// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// A Mattermost channel as returned by /api/v4/users/me/teams/{id}/channels.
// The grouping into public channels, private channels and direct messages
// follows the channel list in Mattermost Mobile (Copyright (c) 2015-present
// Mattermost, Inc., Apache-2.0).

#ifndef FJORDTALK_CHANNEL_H
#define FJORDTALK_CHANNEL_H

#include <QJsonObject>
#include <QString>

struct Channel
{
    // The list sections, in the order they are shown. Channels and direct
    // messages with unread messages are all in UnreadCategory.
    enum Category { UnreadCategory, PublicCategory, PrivateCategory, DirectCategory };

    QString id;
    QString name;
    QString displayName;
    QString type; // "O" public, "P" private, "D" direct, "G" group message
    qint64 lastPostAt = 0;
    qint64 totalMessages = 0; // total_msg_count
    int unreadCount = 0;      // messages the user has not seen
    int mentionCount = 0;     // of which mention the user
    bool deleted = false;

    static Channel fromJson(const QJsonObject &object);

    // Takes the unread and mention counts from the user's channel member
    // record (/users/me/teams/{id}/channels/members).
    void applyMembership(const QJsonObject &member);

    Category category() const;
    bool isDirect() const;
    // For a direct message: the other user's id (the user's own id for a
    // conversation with oneself). Empty for other channels.
    QString partnerId(const QString &ownUserId) const;
};

// Section order first; unreads and direct messages most recent first,
// channels by name.
bool channelLessThan(const Channel &a, const Channel &b);

#endif // FJORDTALK_CHANNEL_H
