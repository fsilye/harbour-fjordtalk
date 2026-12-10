// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_ENDTIME_H
#define FJORDTALK_ENDTIME_H

#include <QCoreApplication>
#include <QDateTime>
#include <QString>

// When a timed status ends, for Do Not Disturb (MyProfile) and the custom
// status (CustomStatus). The keys are Mattermost's custom status durations
// - "thirty_minutes", "one_hour", "four_hours", "today" (end of the day),
// "this_week" (end of Sunday) - and "tomorrow" (09:00 next day, as
// Mattermost's Do Not Disturb menu). "" (Don't clear) and unknown keys
// give an invalid time. All in the phone's local time.
class EndTime
{
    Q_DECLARE_TR_FUNCTIONS(EndTime)

public:
    static QDateTime endFor(const QString &key, const QDateTime &now);
    // "Until 14:30", "Until tomorrow 09:00", "Until Fri 17:00", or the
    // date for later; "" for an invalid end.
    static QString untilText(const QDateTime &end, const QDateTime &now);
};

#endif // FJORDTALK_ENDTIME_H
