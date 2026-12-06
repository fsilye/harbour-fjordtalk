// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_WORKINGHOURS_H
#define FJORDTALK_WORKINGHOURS_H

#include "ICalendar.h"

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QString>
#include <QTime>

// Weekly working hours, read from the iCalendar text (VAVAILABILITY, RFC
// 7953) that Nextcloud keeps for Personal settings → Availability: one
// AVAILABLE block per time of day, repeated on the days in its RRULE.
class WorkingHours
{
public:
    static WorkingHours fromICalendar(const QString &text);

    bool isEmpty() const;
    bool contains(const QDateTime &moment) const;
    // When the last working period before moment ended; invalid when there
    // was none in the past week.
    QDateTime lastEnd(const QDateTime &moment) const;

private:
    struct Period
    {
        QTime start;
        int seconds = 0;
        QList<int> days; // Qt's day numbers, Monday = 1
        QByteArray zone; // IANA id; empty or unknown: the phone's time zone
    };

    static Period parsePeriod(const ICalendar::Component &available);
    static QDateTime startOn(const Period &period, const QDate &date);
    static QDate dateIn(const Period &period, const QDateTime &moment);

    QList<Period> m_periods;
};

#endif // FJORDTALK_WORKINGHOURS_H
