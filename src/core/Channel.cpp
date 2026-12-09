// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Channel.h"

#include <QHash>
#include <QStringList>

#include <array>

namespace {

QString stringValue(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

qint64 numberValue(const QJsonObject &object, const char *key)
{
    return static_cast<qint64>(object.value(QLatin1String(key)).toDouble());
}

bool byName(const Channel &a, const Channel &b)
{
    if (a.muted != b.muted)
        return b.muted;
    return QString::localeAwareCompare(a.displayName.toLower(), b.displayName.toLower()) < 0;
}

// Drafts, Unreads, then the user's categories; Channels as public, private.
std::array<int, 3> sectionRank(const Channel &channel)
{
    const Channel::Category category = channel.category();
    if (category == Channel::DraftCategory || category == Channel::UnreadCategory)
        return {{category, 0, 0}};
    return {{Channel::PublicCategory, channel.place, channel.ownSection ? 0 : channel.kind()}};
}

QHash<QString, QJsonObject> membersByChannel(const QJsonArray &members)
{
    QHash<QString, QJsonObject> byChannel;
    for (const QJsonValue &value : members) {
        const QJsonObject member = value.toObject();
        byChannel.insert(member.value(QStringLiteral("channel_id")).toString(), member);
    }
    return byChannel;
}

} // namespace

Channel Channel::fromJson(const QJsonObject &object)
{
    Channel channel;
    channel.id = stringValue(object, "id");
    channel.name = stringValue(object, "name");
    channel.displayName = stringValue(object, "display_name");
    channel.type = stringValue(object, "type");
    channel.lastPostAt = numberValue(object, "last_post_at");
    channel.totalMessages = numberValue(object, "total_msg_count");
    channel.deleted = numberValue(object, "delete_at") != 0;
    return channel;
}

// As in Mattermost: unread = the channel's message count minus the count
// the user had seen when last viewing it. Muted: only mentions are unread.
void Channel::applyMembership(const QJsonObject &member)
{
    const qint64 seen = numberValue(member, "msg_count");
    const QJsonObject notify = member.value(QStringLiteral("notify_props")).toObject();
    muted = stringValue(notify, "mark_unread") == QLatin1String("mention");
    mentionCount = member.value(QStringLiteral("mention_count")).toInt();
    viewedAt = numberValue(member, "last_viewed_at");
    unreadCount = muted ? mentionCount : int(qMax<qint64>(0, totalMessages - seen));
}

QVector<Channel> Channel::listFromJson(const QJsonArray &array)
{
    QVector<Channel> channels;
    channels.reserve(array.size());
    for (const QJsonValue &value : array) {
        const Channel channel = fromJson(value.toObject());
        if (!channel.deleted)
            channels.append(channel);
    }
    return channels;
}

QVector<Channel> Channel::joinedOnly(const QVector<Channel> &channels, const QJsonArray &members)
{
    const QHash<QString, QJsonObject> byChannel = membersByChannel(members);
    QVector<Channel> kept;
    for (Channel channel : channels) {
        const auto member = byChannel.constFind(channel.id);
        if (member != byChannel.constEnd())
            channel.applyMembership(member.value());
        if (channel.isDirect() || member != byChannel.constEnd())
            kept.append(channel);
    }
    return kept;
}

void Channel::setPlace(int index, const SidebarCategory &category)
{
    place = index;
    position = category.channelIds.indexOf(id);
    categoryId = category.id;
    collapsed = category.collapsed;
    ownSection = index >= 0
                 && (category.type == SidebarCategory::Favorites
                     || category.type == SidebarCategory::Custom);
    sorting = index < 0 && isDirect() ? SidebarCategory::Recent : category.sorting;
}

Channel::Category Channel::category() const
{
    if (!draft.isEmpty())
        return DraftCategory;
    return unreadCount > 0 ? UnreadCategory : kind();
}

QString Channel::section() const
{
    const Category shown = category();
    if (shown == DraftCategory)
        return QStringLiteral("drafts");
    if (shown == UnreadCategory)
        return QStringLiteral("unreads");
    if (ownSection)
        return categoryId;
    if (shown == DirectCategory)
        return QStringLiteral("direct");
    return shown == PrivateCategory ? QStringLiteral("private") : QStringLiteral("public");
}

Channel::Category Channel::kind() const
{
    if (isDirect())
        return DirectCategory;
    return type == QLatin1String("P") ? PrivateCategory : PublicCategory;
}

bool Channel::isDirect() const
{
    return type == QLatin1String("D") || type == QLatin1String("G");
}

// A direct channel is named "<user id>__<user id>".
QString Channel::partnerId(const QString &ownUserId) const
{
    if (type != QLatin1String("D"))
        return QString();
    const QStringList ids = name.split(QStringLiteral("__"));
    if (ids.size() != 2)
        return QString();
    return ids.at(0) == ownUserId ? ids.at(1) : ids.at(0);
}

bool channelLessThan(const Channel &a, const Channel &b)
{
    if (sectionRank(a) != sectionRank(b))
        return sectionRank(a) < sectionRank(b);
    if (a.category() == Channel::DraftCategory && a.draftAt != b.draftAt)
        return a.draftAt > b.draftAt;
    const bool byRecency = a.category() == Channel::UnreadCategory
                           || a.sorting == SidebarCategory::Recent;
    if (byRecency && a.lastPostAt != b.lastPostAt)
        return a.lastPostAt > b.lastPostAt;
    if (a.sorting == SidebarCategory::Manual && a.position != b.position)
        return a.position < b.position;
    return byName(a, b);
}
