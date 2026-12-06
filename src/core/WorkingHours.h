// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_WORKINGHOURS_H
#define FJORDTALK_WORKINGHOURS_H

#include <QString>
#include <QVariantList>

// The user's working hours: one entry per weekday, Monday first, as a map
// { enabled (bool), start ("HH:mm"), end ("HH:mm"), place ("office" or
// "home") }. Stored as compact JSON in the user's Mattermost profile
// (props.PropKey), so every device of the user sees the same.
namespace WorkingHours {

constexpr int Days = 7;
extern const char PropKey[];

// Monday to Friday 08:00-16:00 at the office, the weekend off.
QVariantList defaults();
// The stored JSON; anything missing or invalid takes the default.
QVariantList fromJson(const QString &json);
QString toJson(const QVariantList &days);
// One day made valid (times as HH:mm, a known place).
QVariantMap normalized(const QVariantMap &day, const QVariantMap &fallback);

} // namespace WorkingHours

#endif // FJORDTALK_WORKINGHOURS_H
