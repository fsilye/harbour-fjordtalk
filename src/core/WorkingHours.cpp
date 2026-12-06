// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "WorkingHours.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTime>

namespace WorkingHours {

const char PropKey[] = "fjordtalk_working_hours";

namespace {

const QString TimeFormat = QStringLiteral("HH:mm");

QVariantMap day(bool enabled)
{
    return QVariantMap{{QStringLiteral("enabled"), enabled},
                       {QStringLiteral("start"), QStringLiteral("08:00")},
                       {QStringLiteral("end"), QStringLiteral("16:00")},
                       {QStringLiteral("place"), QStringLiteral("office")}};
}

QString validTime(const QVariant &value, const QVariant &fallback)
{
    const QTime time = QTime::fromString(value.toString(), TimeFormat);
    return time.isValid() ? time.toString(TimeFormat) : fallback.toString();
}

} // namespace

QVariantList defaults()
{
    QVariantList days;
    for (int i = 0; i < Days; ++i)
        days.append(day(i < 5));
    return days;
}

QVariantMap normalized(const QVariantMap &day, const QVariantMap &fallback)
{
    const QString place = day.value(QStringLiteral("place")).toString();
    return QVariantMap{
        {QStringLiteral("enabled"),
         day.value(QStringLiteral("enabled"), fallback.value(QStringLiteral("enabled"))).toBool()},
        {QStringLiteral("start"), validTime(day.value(QStringLiteral("start")),
                                            fallback.value(QStringLiteral("start")))},
        {QStringLiteral("end"), validTime(day.value(QStringLiteral("end")),
                                          fallback.value(QStringLiteral("end")))},
        {QStringLiteral("place"), place == QLatin1String("home") ? place
                                                                 : QStringLiteral("office")}};
}

QVariantList fromJson(const QString &json)
{
    const QVariantList stored = QJsonDocument::fromJson(json.toUtf8()).array().toVariantList();
    QVariantList days = defaults();
    for (int i = 0; i < Days && i < stored.size(); ++i)
        days[i] = normalized(stored.at(i).toMap(), days.at(i).toMap());
    return days;
}

QString toJson(const QVariantList &days)
{
    return QString::fromUtf8(
        QJsonDocument(QJsonArray::fromVariantList(days)).toJson(QJsonDocument::Compact));
}

} // namespace WorkingHours
