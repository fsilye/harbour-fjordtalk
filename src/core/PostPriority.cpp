// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "PostPriority.h"

namespace {

const QString PriorityKey = QStringLiteral("priority");
const QString RequestedAckKey = QStringLiteral("requested_ack");
const QString PersistentKey = QStringLiteral("persistent_notifications");

} // namespace

QString PostPriority::read(const QJsonObject &object)
{
    const QString priority = object.value(PriorityKey).toObject().value(PriorityKey).toString();
    const bool known = priority == QLatin1String("important")
                       || priority == QLatin1String("urgent");
    return known ? priority : QString();
}

QJsonObject PostPriority::changed(const QJsonObject &object, const QString &priority)
{
    const QJsonObject old = object.value(PriorityKey).toObject();
    return {{PriorityKey, priority},
            {RequestedAckKey, old.value(RequestedAckKey).toBool()},
            {PersistentKey, false}};
}
