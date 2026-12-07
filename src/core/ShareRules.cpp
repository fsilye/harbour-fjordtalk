// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ShareRules.h"

#include <algorithm>

namespace {

const QList<int> UsualDays{1, 7, 30, 90};

QJsonObject child(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toObject();
}

bool flag(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toBool();
}

} // namespace

ShareRules ShareRules::fromCapabilities(const QJsonObject &data)
{
    const QJsonObject links =
        child(child(child(data, "capabilities"), "files_sharing"), "public");
    const QJsonObject expiry = child(links, "expire_date");
    ShareRules rules;
    rules.linksAllowed = flag(links, "enabled");
    rules.passwordRequired = flag(child(links, "password"), "enforced");
    if (flag(expiry, "enabled")) {
        const int days = expiry.value(QStringLiteral("days")).toInt();
        rules.defaultDays = expiry.value(QStringLiteral("default_days")).toInt(days);
        rules.expiryRequired = flag(expiry, "enforced") && days > 0;
        rules.maxDays = rules.expiryRequired ? days : 0;
    }
    return rules;
}

QList<int> ShareRules::expiryChoices() const
{
    QList<int> days = UsualDays;
    for (int extra : {defaultDays, maxDays}) {
        if (extra > 0 && !days.contains(extra))
            days.append(extra);
    }
    std::sort(days.begin(), days.end());
    while (expiryRequired && days.last() > maxDays)
        days.removeLast();
    if (!expiryRequired)
        days.prepend(0);
    return days;
}
