// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "CalendarEvents.h"
#include "ICalendar.h"

#include <QRegularExpression>

namespace {

bool hasValue(const ICalendar::Component &event, const QString &name, const QString &value)
{
    return ICalendar::lineNamed(event, name).value.compare(value, Qt::CaseInsensitive) == 0;
}

bool declined(const ICalendar::Component &event, const QStringList &ownAddresses)
{
    for (const ICalendar::Line &line : event) {
        if (line.name == QLatin1String("ATTENDEE")
            && ownAddresses.contains(line.value, Qt::CaseInsensitive)
            && line.parameter(QStringLiteral("PARTSTAT"))
                       .compare(QLatin1String("DECLINED"), Qt::CaseInsensitive)
                   == 0)
            return true;
    }
    return false;
}

// Invalid for a date without a time (an all-day event).
QDateTime momentOf(const ICalendar::Line &line)
{
    const QTime time = ICalendar::timeOf(line);
    return time.isValid()
               ? ICalendar::momentIn(ICalendar::zoneOf(line), ICalendar::dateOf(line), time)
               : QDateTime();
}

// "PT1H30M", "P1D", "P2W"
qint64 secondsIn(const QString &duration)
{
    static const QRegularExpression pattern(QStringLiteral(
        "^\\+?P(?:(\\d+)W)?(?:(\\d+)D)?(?:T(?:(\\d+)H)?(?:(\\d+)M)?(?:(\\d+)S)?)?$"));
    const QRegularExpressionMatch match = pattern.match(duration);
    const qint64 days = match.captured(1).toLongLong() * 7 + match.captured(2).toLongLong();
    const qint64 hours = days * 24 + match.captured(3).toLongLong();
    const qint64 minutes = hours * 60 + match.captured(4).toLongLong();
    return minutes * 60 + match.captured(5).toLongLong();
}

Meeting timesOf(const ICalendar::Component &event)
{
    Meeting meeting;
    meeting.start = momentOf(ICalendar::lineNamed(event, QStringLiteral("DTSTART")));
    meeting.end = momentOf(ICalendar::lineNamed(event, QStringLiteral("DTEND")));
    if (meeting.start.isValid() && !meeting.end.isValid())
        meeting.end = meeting.start.addSecs(
            secondsIn(ICalendar::lineNamed(event, QStringLiteral("DURATION")).value));
    return meeting;
}

} // namespace

QList<Meeting> CalendarEvents::meetings(const QString &text, const QStringList &ownAddresses)
{
    QList<Meeting> found;
    for (const ICalendar::Component &event :
         ICalendar::components(text, QStringLiteral("VEVENT"))) {
        if (hasValue(event, QStringLiteral("STATUS"), QStringLiteral("CANCELLED"))
            || hasValue(event, QStringLiteral("TRANSP"), QStringLiteral("TRANSPARENT"))
            || declined(event, ownAddresses))
            continue;
        const Meeting meeting = timesOf(event);
        if (meeting.start.isValid() && meeting.start < meeting.end)
            found.append(meeting);
    }
    return found;
}
