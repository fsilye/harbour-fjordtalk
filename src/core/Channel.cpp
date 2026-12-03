// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Channel.h"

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

Channel::Category Channel::category() const
{
    if (unreadCount > 0)
        return UnreadCategory;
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
    const bool byRecency = a.category() == Channel::UnreadCategory
                           || a.category() == Channel::DirectCategory;
    if (byRecency && a.lastPostAt != b.lastPostAt)
        return a.lastPostAt > b.lastPostAt;
    return byName(a, b);
}
