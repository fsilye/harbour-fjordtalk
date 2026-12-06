// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CALENDAREVENTS_H
#define FJORDTALK_CALENDAREVENTS_H

#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

// The times of a meeting; nothing else of an event is kept.
struct Meeting
{
    QDateTime start;
    QDateTime end;
};

namespace CalendarEvents {

// The meetings in iCalendar text whose repeating events the server has
// expanded: every event with a time of day that is not cancelled, not
// marked as free and not declined by the user (ownAddresses: their
// "mailto:..." addresses).
QList<Meeting> meetings(const QString &text, const QStringList &ownAddresses);

} // namespace CalendarEvents

#endif // FJORDTALK_CALENDAREVENTS_H
