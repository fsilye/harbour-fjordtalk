// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ICalendar.h"

#include <QTimeZone>

namespace {

// Long lines are folded: a line that starts with a blank continues the
// one before.
QStringList unfoldedLines(QString text)
{
    text.remove(QLatin1Char('\r'));
    text.remove(QStringLiteral("\n "));
    text.remove(QStringLiteral("\n\t"));
    return text.split(QLatin1Char('\n'), QString::SkipEmptyParts);
}

// Separators inside quotes do not count: ATTENDEE;CN="Doe; Jane":mailto:...
ICalendar::Line parseLine(const QString &text)
{
    ICalendar::Line line;
    QStringList parts(QString{});
    bool quoted = false;
    int at = 0;
    for (; at < text.size(); ++at) {
        const QChar character = text.at(at);
        if (character == QLatin1Char('"'))
            quoted = !quoted;
        else if (!quoted && character == QLatin1Char(':'))
            break;
        else if (!quoted && character == QLatin1Char(';'))
            parts.append(QString());
        else
            parts.last().append(character);
    }
    line.name = parts.takeFirst().trimmed().toUpper();
    line.parameters = parts;
    line.value = text.mid(at + 1).trimmed();
    return line;
}

} // namespace

QString ICalendar::Line::parameter(const QString &key) const
{
    for (const QString &parameter : parameters) {
        if (parameter.startsWith(key + QLatin1Char('='), Qt::CaseInsensitive))
            return parameter.mid(key.size() + 1);
    }
    return QString();
}

QList<ICalendar::Component> ICalendar::components(const QString &text, const QString &name)
{
    QList<Component> found;
    QStringList open; // the components around the current line
    for (const QString &content : unfoldedLines(text)) {
        const Line line = parseLine(content);
        if (line.name == QLatin1String("BEGIN")) {
            open.append(line.value.toUpper());
            if (open.last() == name)
                found.append(Component());
        } else if (line.name == QLatin1String("END")) {
            if (!open.isEmpty())
                open.removeLast();
        } else if (!open.isEmpty() && open.last() == name) {
            found.last().append(line);
        }
    }
    return found;
}

ICalendar::Line ICalendar::lineNamed(const Component &component, const QString &name)
{
    for (const Line &line : component) {
        if (line.name == name)
            return line;
    }
    return Line();
}

QDate ICalendar::dateOf(const Line &line)
{
    return QDate::fromString(line.value.left(8), QStringLiteral("yyyyMMdd"));
}

QTime ICalendar::timeOf(const Line &line)
{
    return QTime::fromString(line.value.mid(9, 6), QStringLiteral("HHmmss"));
}

QByteArray ICalendar::zoneOf(const Line &line)
{
    if (line.value.endsWith(QLatin1Char('Z')))
        return QByteArrayLiteral("UTC");
    return line.parameter(QStringLiteral("TZID")).toUtf8();
}

QDateTime ICalendar::momentIn(const QByteArray &zone, const QDate &date, const QTime &time)
{
    const QTimeZone timeZone(zone);
    return timeZone.isValid() ? QDateTime(date, time, timeZone) : QDateTime(date, time);
}
