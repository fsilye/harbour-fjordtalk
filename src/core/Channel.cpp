// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Channel.h"

#include <QHash>
#include <QStringList>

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
    return QString::localeAwareCompare(a.displayName.toLower(), b.displayName.toLower()) < 0;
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
// the user had seen when last viewing it.
void Channel::applyMembership(const QJsonObject &member)
{
    const qint64 seen = numberValue(member, "msg_count");
    unreadCount = int(qMax<qint64>(0, totalMessages - seen));
    mentionCount = member.value(QStringLiteral("mention_count")).toInt();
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

Channel::Category Channel::category() const
{
    if (!draft.isEmpty())
        return DraftCategory;
    return unreadCount > 0 ? UnreadCategory : kind();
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
    if (a.category() != b.category())
        return a.category() < b.category();
    if (a.category() == Channel::DraftCategory && a.draftAt != b.draftAt)
        return a.draftAt > b.draftAt;
    const bool byRecency = a.category() == Channel::UnreadCategory
                           || a.category() == Channel::DirectCategory;
    if (byRecency && a.lastPostAt != b.lastPostAt)
        return a.lastPostAt > b.lastPostAt;
    return byName(a, b);
}
