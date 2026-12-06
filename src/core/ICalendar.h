// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_ICALENDAR_H
#define FJORDTALK_ICALENDAR_H

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

// Reading iCalendar text (RFC 5545), as far as FjordTalk needs it.
namespace ICalendar {

// One content line: NAME;PARAMETER=...:VALUE
struct Line
{
    QString name; // upper case
    QStringList parameters;
    QString value;

    // The parameter's value without quotes, or "".
    QString parameter(const QString &key) const;
};

using Component = QList<Line>;

// Every component of that name (upper case, e.g. "VEVENT") with its own
// lines, without those of components inside it (e.g. VALARM).
QList<Component> components(const QString &text, const QString &name);

// The first line of that name; an empty one when there is none.
Line lineNamed(const Component &component, const QString &name);

// "20261206T080000", with a Z for UTC or the time zone in TZID.
QDate dateOf(const Line &line);
QTime timeOf(const Line &line);
QByteArray zoneOf(const Line &line);

// An empty or unknown zone means the phone's own time zone.
QDateTime momentIn(const QByteArray &zone, const QDate &date, const QTime &time);

} // namespace ICalendar

#endif // FJORDTALK_ICALENDAR_H
