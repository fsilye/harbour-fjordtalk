// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "WorkingHours.h"

#include <QTimeZone>

namespace {

const int DaySeconds = 24 * 60 * 60;
const int DaysBack = 8;
const QStringList DayNames{QStringLiteral("MO"), QStringLiteral("TU"), QStringLiteral("WE"),
                           QStringLiteral("TH"), QStringLiteral("FR"), QStringLiteral("SA"),
                           QStringLiteral("SU")};

QString rulePart(const QString &rule, const QString &key)
{
    for (const QString &part : rule.split(QLatin1Char(';'))) {
        if (part.startsWith(key + QLatin1Char('='), Qt::CaseInsensitive))
            return part.mid(key.size() + 1).toUpper();
    }
    return QString();
}

// The days of a weekly rule; without BYDAY the day it starts on. Nextcloud
// only writes weekly rules, others are ignored.
QList<int> daysOf(const QString &rule, const QDate &first)
{
    QList<int> days;
    if (rulePart(rule, QStringLiteral("FREQ")) != QLatin1String("WEEKLY"))
        return days;
    const QString names = rulePart(rule, QStringLiteral("BYDAY"));
    if (names.isEmpty() && first.isValid())
        days.append(first.dayOfWeek());
    for (const QString &name : names.split(QLatin1Char(','), QString::SkipEmptyParts)) {
        const int index = DayNames.indexOf(name.trimmed());
        if (index >= 0)
            days.append(index + 1);
    }
    return days;
}

// An end at or before the start is on the next day.
int secondsBetween(const QTime &start, const QTime &end)
{
    const int seconds = start.secsTo(end);
    return seconds > 0 ? seconds : seconds + DaySeconds;
}

} // namespace

WorkingHours WorkingHours::fromICalendar(const QString &text)
{
    WorkingHours hours;
    for (const ICalendar::Component &available :
         ICalendar::components(text, QStringLiteral("AVAILABLE"))) {
        const Period period = parsePeriod(available);
        if (period.start.isValid() && period.seconds > 0 && !period.days.isEmpty())
            hours.m_periods.append(period);
    }
    return hours;
}

WorkingHours::Period WorkingHours::parsePeriod(const ICalendar::Component &available)
{
    const ICalendar::Line start = ICalendar::lineNamed(available, QStringLiteral("DTSTART"));
    const QTime end =
        ICalendar::timeOf(ICalendar::lineNamed(available, QStringLiteral("DTEND")));
    Period period;
    period.start = ICalendar::timeOf(start);
    period.zone = ICalendar::zoneOf(start);
    if (period.start.isValid() && end.isValid())
        period.seconds = secondsBetween(period.start, end);
    period.days = daysOf(ICalendar::lineNamed(available, QStringLiteral("RRULE")).value,
                         ICalendar::dateOf(start));
    return period;
}

bool WorkingHours::isEmpty() const
{
    return m_periods.isEmpty();
}

bool WorkingHours::contains(const QDateTime &moment) const
{
    for (const Period &period : m_periods) {
        const QDate today = dateIn(period, moment);
        for (int back = 0; back <= 1; ++back) { // 1: it may have begun yesterday
            const QDate date = today.addDays(-back);
            const QDateTime start = startOn(period, date);
            if (period.days.contains(date.dayOfWeek()) && start <= moment
                && moment < start.addSecs(period.seconds))
                return true;
        }
    }
    return false;
}

QDateTime WorkingHours::lastEnd(const QDateTime &moment) const
{
    QDateTime last;
    for (const Period &period : m_periods) {
        const QDate today = dateIn(period, moment);
        for (int back = 0; back <= DaysBack; ++back) {
            const QDate date = today.addDays(-back);
            const QDateTime end = startOn(period, date).addSecs(period.seconds);
            if (period.days.contains(date.dayOfWeek()) && end <= moment
                && (!last.isValid() || end > last))
                last = end;
        }
    }
    return last;
}

QDateTime WorkingHours::startOn(const Period &period, const QDate &date)
{
    return ICalendar::momentIn(period.zone, date, period.start);
}

QDate WorkingHours::dateIn(const Period &period, const QDateTime &moment)
{
    const QTimeZone zone(period.zone);
    return zone.isValid() ? moment.toTimeZone(zone).date() : moment.toLocalTime().date();
}
