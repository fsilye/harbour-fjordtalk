// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "GeoText.h"

#include <QRegularExpression>

#include <cstring>

namespace GeoText {

namespace {

const char Alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
const int MaxCodeChars = 9;   // after the zoom character
const int MaxCoordBits = 30;

Place checked(double latitude, double longitude)
{
    Place place;
    place.latitude = latitude;
    place.longitude = longitude;
    place.valid = latitude >= -90 && latitude <= 90 && longitude >= -180 && longitude <= 180
                  && !(latitude == 0 && longitude == 0);
    return place;
}

// Organic Maps' short code: a zoom character, then up to nine characters
// whose bits alternate between latitude and longitude, highest first.
Place fromShareCode(const QString &code)
{
    const QString point = code.mid(1, MaxCodeChars);
    if (point.isEmpty())
        return Place();
    qint64 latitude = 0;
    qint64 longitude = 0;
    int shift = MaxCoordBits - 3;
    for (const QChar c : point) {
        const char *found = c.unicode() < 128 ? strchr(Alphabet, c.toLatin1()) : nullptr;
        if (!found || c.toLatin1() == 0)
            return Place();
        const int bits = int(found - Alphabet);
        const qint64 latBits = ((bits >> 5) & 1) << 2 | ((bits >> 3) & 1) << 1 | ((bits >> 1) & 1);
        const qint64 lonBits = ((bits >> 4) & 1) << 2 | ((bits >> 2) & 1) << 1 | (bits & 1);
        latitude |= latBits << shift;
        longitude |= lonBits << shift;
        shift -= 3;
    }
    if (point.size() < MaxCodeChars + 1) {
        const qint64 middle = qint64(1) << (3 * (MaxCodeChars + 1 - point.size()) - 1);
        latitude += middle;
        longitude += middle;
    }
    return checked(double(latitude) / double((qint64(1) << MaxCoordBits) - 1) * 180.0 - 90.0,
                   double(longitude) / double(qint64(1) << MaxCoordBits) * 360.0 - 180.0);
}

Place fromPair(const QRegularExpressionMatch &match)
{
    return checked(match.captured(1).toDouble(), match.captured(2).toDouble());
}

} // namespace

Place parse(const QString &text)
{
    const QString trimmed = text.trimmed();
    const QRegularExpression shareLink(
        QStringLiteral("(?:omaps\\.app|ge0\\.me|ge0:/)/([A-Za-z0-9_-]{2,10})"));
    const QRegularExpressionMatch link = shareLink.match(trimmed);
    if (link.hasMatch())
        return fromShareCode(link.captured(1));
    const QString number = QStringLiteral("(-?\\d{1,3}(?:\\.\\d+)?)");
    const QRegularExpression latLon(QStringLiteral("lat=") + number
                                    + QStringLiteral(".*lon=") + number);
    QRegularExpressionMatch match = latLon.match(trimmed);
    if (match.hasMatch())
        return fromPair(match);
    const QRegularExpression pair(number + QStringLiteral("\\s*[,; ]\\s*") + number);
    match = pair.match(trimmed);
    return match.hasMatch() ? fromPair(match) : Place();
}

QString format(double latitude, double longitude)
{
    return QStringLiteral("%1, %2").arg(latitude, 0, 'f', 5).arg(longitude, 0, 'f', 5);
}

} // namespace GeoText
