// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "WorkingHours.h"

#include <QStringList>
#include <QTimeZone>

namespace {

const int DaySeconds = 24 * 60 * 60;
const int DaysBack = 8;
const QStringList DayNames{QStringLiteral("MO"), QStringLiteral("TU"), QStringLiteral("WE"),
                           QStringLiteral("TH"), QStringLiteral("FR"), QStringLiteral("SA"),
                           QStringLiteral("SU")};

// One content line: NAME;PARAMETER=...:VALUE
struct Line
{
    QString name;
    QStringList parameters;
    QString value;
};

Line parseLine(const QString &text)
{
    const int colon = text.indexOf(QLatin1Char(':'));
    Line line;
    line.parameters = text.left(colon).split(QLatin1Char(';'));
    line.name = line.parameters.takeFirst().toUpper();
    line.value = colon < 0 ? QString() : text.mid(colon + 1).trimmed();
    return line;
}

// Long lines are folded: a line that starts with a blank continues the
// one before.
QStringList unfoldedLines(QString text)
{
    text.remove(QLatin1Char('\r'));
    text.remove(QStringLiteral("\n "));
    text.remove(QStringLiteral("\n\t"));
    return text.split(QLatin1Char('\n'), QString::SkipEmptyParts);
}

// "20261206T080000" (or with a Z for UTC)
QTime timeOf(const Line &line)
{
    return QTime::fromString(line.value.mid(9, 6), QStringLiteral("HHmmss"));
}

QDate dateOf(const Line &line)
{
    return QDate::fromString(line.value.left(8), QStringLiteral("yyyyMMdd"));
}

QByteArray zoneOf(const Line &line)
{
    if (line.value.endsWith(QLatin1Char('Z')))
        return QByteArrayLiteral("UTC");
    for (const QString &parameter : line.parameters) {
        if (parameter.startsWith(QLatin1String("TZID="), Qt::CaseInsensitive))
            return parameter.mid(5).remove(QLatin1Char('"')).toUtf8();
    }
    return QByteArray();
}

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
    QStringList block;
    bool inside = false;
    for (const QString &line : unfoldedLines(text)) {
        const QString tag = line.trimmed().toUpper();
        if (tag == QLatin1String("BEGIN:AVAILABLE")) {
            inside = true;
            block.clear();
        } else if (tag == QLatin1String("END:AVAILABLE")) {
            inside = false;
            const Period period = parsePeriod(block);
            if (period.start.isValid() && period.seconds > 0 && !period.days.isEmpty())
                hours.m_periods.append(period);
        } else if (inside) {
            block.append(line);
        }
    }
    return hours;
}

WorkingHours::Period WorkingHours::parsePeriod(const QStringList &lines)
{
    Period period;
    QTime end;
    QDate first;
    QString rule;
    for (const QString &text : lines) {
        const Line line = parseLine(text);
        if (line.name == QLatin1String("DTSTART")) {
            period.start = timeOf(line);
            period.zone = zoneOf(line);
            first = dateOf(line);
        } else if (line.name == QLatin1String("DTEND")) {
            end = timeOf(line);
        } else if (line.name == QLatin1String("RRULE")) {
            rule = line.value;
        }
    }
    if (period.start.isValid() && end.isValid())
        period.seconds = secondsBetween(period.start, end);
    period.days = daysOf(rule, first);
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
    const QTimeZone zone(period.zone);
    return zone.isValid() ? QDateTime(date, period.start, zone) : QDateTime(date, period.start);
}

QDate WorkingHours::dateIn(const Period &period, const QDateTime &moment)
{
    const QTimeZone zone(period.zone);
    return zone.isValid() ? moment.toTimeZone(zone).date() : moment.toLocalTime().date();
}
