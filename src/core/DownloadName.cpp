// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "DownloadName.h"

#include <QFileInfo>

namespace {

const int MaxBytes = 200; // of 255, with room for " (1)"
const int MaxSuffix = 20;

// Control characters, and format characters such as those that turn the
// text around, which can make a name look like it has another extension.
bool invisible(QChar c)
{
    return c.category() == QChar::Other_Control || c.category() == QChar::Other_Format;
}

// With the dot; empty when there is none.
QString suffixOf(const QString &name)
{
    const int dot = name.lastIndexOf(QLatin1Char('.'));
    return dot > 0 && name.size() - dot <= MaxSuffix ? name.mid(dot) : QString();
}

QString shortened(const QString &name)
{
    const QString suffix = suffixOf(name);
    QString base = name.left(name.size() - suffix.size());
    while (!base.isEmpty() && (base + suffix).toUtf8().size() > MaxBytes)
        base.chop(base.at(base.size() - 1).isLowSurrogate() ? 2 : 1);
    return base + suffix;
}

} // namespace

QString DownloadName::safe(const QString &name)
{
    QString result;
    for (const QChar c : name) {
        if (c == QLatin1Char('/') || c == QLatin1Char('\\'))
            result.clear(); // only the last part
        else if (!invisible(c))
            result.append(c);
    }
    result = result.trimmed();
    while (result.startsWith(QLatin1Char('.')))
        result.remove(0, 1);
    return result.isEmpty() ? QStringLiteral("attachment") : shortened(result);
}

QString DownloadName::freePath(const QString &folder, const QString &name)
{
    const QString suffix = suffixOf(name);
    const QString base = folder + QLatin1Char('/') + name.left(name.size() - suffix.size());
    QString path = base + suffix;
    // A dangling link is also in the way.
    for (int i = 1; QFileInfo::exists(path) || QFileInfo(path).isSymLink(); ++i)
        path = base + QStringLiteral(" (%1)").arg(i) + suffix;
    return path;
}
