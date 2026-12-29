// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "UserDetails.h"

#include <QStringList>

namespace {

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

QString fullName(const QJsonObject &user)
{
    const QStringList parts{text(user, "first_name"), text(user, "last_name")};
    return parts.join(QLatin1Char(' ')).trimmed();
}

// The time zone the user's clients use.
QString timeZone(const QJsonObject &user)
{
    const QJsonObject zone = user.value(QStringLiteral("timezone")).toObject();
    const bool automatic = text(zone, "useAutomaticTimezone") != QLatin1String("false");
    const QString chosen = text(zone, automatic ? "automaticTimezone" : "manualTimezone");
    return chosen.isEmpty() ? text(zone, automatic ? "manualTimezone" : "automaticTimezone")
                            : chosen;
}

} // namespace

QVariantMap userDetails(const QJsonObject &user)
{
    QVariantMap details;
    details.insert(QStringLiteral("userId"), text(user, "id"));
    details.insert(QStringLiteral("username"), text(user, "username"));
    details.insert(QStringLiteral("fullName"), fullName(user));
    details.insert(QStringLiteral("nickname"), text(user, "nickname"));
    details.insert(QStringLiteral("position"), text(user, "position"));
    details.insert(QStringLiteral("email"), text(user, "email"));
    details.insert(QStringLiteral("timeZone"), timeZone(user));
    details.insert(QStringLiteral("bot"), user.value(QStringLiteral("is_bot")).toBool());
    return details;
}
