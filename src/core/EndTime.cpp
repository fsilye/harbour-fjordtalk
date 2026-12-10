// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "EndTime.h"

#include <QLocale>

namespace {

QDateTime endOfDay(const QDate &date)
{
    return QDateTime(date, QTime(23, 59, 59));
}

} // namespace

QDateTime EndTime::endFor(const QString &key, const QDateTime &now)
{
    const QDate today = now.date();
    if (key == QLatin1String("thirty_minutes"))
        return now.addSecs(30 * 60);
    if (key == QLatin1String("one_hour"))
        return now.addSecs(60 * 60);
    if (key == QLatin1String("four_hours"))
        return now.addSecs(4 * 60 * 60);
    if (key == QLatin1String("today"))
        return endOfDay(today);
    if (key == QLatin1String("this_week"))
        return endOfDay(today.addDays(7 - today.dayOfWeek()));
    if (key == QLatin1String("tomorrow"))
        return QDateTime(today.addDays(1), QTime(9, 0));
    return QDateTime();
}

QString EndTime::untilText(const QDateTime &end, const QDateTime &now)
{
    if (!end.isValid())
        return QString();
    const QDateTime local = end.toLocalTime();
    const QLocale locale;
    const QString time = locale.toString(local.time(), QLocale::ShortFormat);
    const qint64 days = now.date().daysTo(local.date());
    if (days <= 0)
        return tr("Until %1").arg(time);
    if (days == 1)
        return tr("Until tomorrow %1").arg(time);
    if (days < 7)
        return tr("Until %1 %2")
            .arg(locale.dayName(local.date().dayOfWeek(), QLocale::ShortFormat), time);
    return tr("Until %1").arg(locale.toString(local, QLocale::ShortFormat));
}
