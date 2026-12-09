// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// A Mattermost channel as returned by /api/v4/users/me/teams/{id}/channels.
// The grouping into public channels, private channels and direct messages,
// what counts as unread in a muted channel and the sorting within a category
// follow the channel list in Mattermost Mobile (app/utils/categories.ts,
// Copyright (c) 2015-present Mattermost, Inc., Apache-2.0).

#ifndef FJORDTALK_CHANNEL_H
#define FJORDTALK_CHANNEL_H

#include "core/SidebarCategory.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QVector>
#include <QString>

struct Channel
{
    // Every chat is in one: with an unsent message in DraftCategory (unread
    // or not), else with unread messages in UnreadCategory. These two come
    // first in the list; the rest is in the user's categories (setPlace()).
    enum Category { DraftCategory, UnreadCategory, PublicCategory, PrivateCategory, DirectCategory };

    QString id;
    QString name;
    QString displayName;
    QString type; // "O" public, "P" private, "D" direct, "G" group message
    qint64 lastPostAt = 0;
    qint64 totalMessages = 0; // total_msg_count
    int unreadCount = 0;      // messages the user has not seen; only mentions when muted
    int mentionCount = 0;     // of which mention the user
    qint64 viewedAt = 0;      // last_viewed_at: when the user last read it
    bool deleted = false;
    QString draft;      // the start of the unsent message, see DraftSync
    qint64 draftAt = 0; // when it was written
    bool muted = false;

    // Where it is in the user's categories, see CategorySync; without them
    // public channels, private channels and direct messages in this order.
    int place = -1;     // the category's
    int position = 0;   // the chat's in the category
    QString categoryId;
    bool collapsed = false; // the category is
    bool ownSection = false; // Favorites or one of the user's own categories
    SidebarCategory::Sorting sorting = SidebarCategory::ByName;

    // A row for one scheduled message in this chat (the chat itself has its
    // own row): its id, see ScheduledPosts; "draft" then sums it up.
    QString scheduledId;

    // A collapsed category's only row: there to show its header.
    bool placeholder = false;
    // The section() the list shows it in; it stays there after being read
    // until the list is arranged again.
    QString shownIn;

    static Channel fromJson(const QJsonObject &object);
    // A channel list from the REST API, without deleted channels.
    static QVector<Channel> listFromJson(const QJsonArray &array);
    // The channels the user's channel members list (/users/me/teams/{id}/
    // channels/members) includes, with their unread counts; direct and
    // group messages are always the user's own and always kept.
    static QVector<Channel> joinedOnly(const QVector<Channel> &channels,
                                       const QJsonArray &members);

    // Takes the unread and mention counts and whether it is muted from the user's channel member
    // record (/users/me/teams/{id}/channels/members).
    void applyMembership(const QJsonObject &member);

    void setPlace(int index, const SidebarCategory &category);

    Category category() const;
    // Names the list section: "drafts", "unreads", "public", "private",
    // "direct" or the id of an ownSection category. Mattermost's Channels
    // category is two sections, public and private.
    QString section() const;
    // The section ignoring drafts and unread messages: public, private or direct.
    Category kind() const;
    bool isDirect() const;
    // For a direct message: the other user's id (the user's own id for a
    // conversation with oneself). Empty for other channels.
    QString partnerId(const QString &ownUserId) const;
};

// Section order first; drafts and unreads most recent first, the rest as
// chosen for its category (by name: muted ones last).
bool channelLessThan(const Channel &a, const Channel &b);

#endif // FJORDTALK_CHANNEL_H
