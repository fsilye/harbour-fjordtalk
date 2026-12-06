// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ChannelName.h"

namespace {

const int MaxLength = 64;
const int MinLength = 2;

// æ, ø and å do not decompose into a base letter.
QString spelledOut(QChar c)
{
    switch (c.unicode()) {
    case 0x00E6: return QStringLiteral("ae"); // æ
    case 0x00F8: return QStringLiteral("o");  // ø
    case 0x00DF: return QStringLiteral("ss"); // ß
    default: return QString(c);
    }
}

} // namespace

QString channelNameFor(const QString &displayName, const QString &fallback)
{
    QString plain;
    for (const QChar c : displayName.toLower())
        plain += spelledOut(c);
    plain = plain.normalized(QString::NormalizationForm_D);
    QString name;
    for (const QChar c : plain) {
        if (c.category() == QChar::Mark_NonSpacing)
            continue;
        const bool allowed = (c >= QLatin1Char('a') && c <= QLatin1Char('z'))
                             || (c >= QLatin1Char('0') && c <= QLatin1Char('9'));
        if (allowed)
            name += c;
        else if (!name.endsWith(QLatin1Char('-')))
            name += QLatin1Char('-');
    }
    name = name.left(MaxLength);
    while (name.startsWith(QLatin1Char('-')))
        name.remove(0, 1);
    while (name.endsWith(QLatin1Char('-')))
        name.chop(1);
    return name.size() < MinLength ? fallback : name;
}
