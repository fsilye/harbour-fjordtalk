// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Channel.h"

#include <QStringList>

namespace {

QString stringValue(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

qint64 timeValue(const QJsonObject &object, const char *key)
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
    channel.lastPostAt = timeValue(object, "last_post_at");
    channel.deleted = timeValue(object, "delete_at") != 0;
    return channel;
}

Channel::Category Channel::category() const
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
    if (a.isDirect() && a.lastPostAt != b.lastPostAt)
        return a.lastPostAt > b.lastPostAt;
    return byName(a, b);
}
