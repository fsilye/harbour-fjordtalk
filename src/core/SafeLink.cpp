// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "SafeLink.h"

#include <QUrl>

namespace {

bool hasScheme(const QUrl &url, std::initializer_list<const char *> schemes)
{
    const QString scheme = url.scheme().toLower();
    for (const char *allowed : schemes) {
        if (scheme == QLatin1String(allowed))
            return true;
    }
    return false;
}

// http(s) with a host that is not the phone itself.
bool isWeb(const QUrl &url)
{
    if (!url.isValid() || !hasScheme(url, {"http", "https"}))
        return false;
    const QString host = url.host().toLower();
    return !host.isEmpty() && host != QLatin1String("localhost")
        && !host.endsWith(QLatin1String(".localhost")) && !host.startsWith(QLatin1String("127."))
        && host != QLatin1String("0.0.0.0") && host != QLatin1String("::1")
        && host != QLatin1String("[::1]");
}

} // namespace

bool SafeLink::canOpen(const QString &url)
{
    const QUrl parsed(url.trimmed(), QUrl::StrictMode);
    if (isWeb(parsed))
        return true;
    return parsed.isValid() && hasScheme(parsed, {"mailto"}) && !parsed.path().isEmpty();
}

bool SafeLink::isWebAddress(const QString &url)
{
    return isWeb(QUrl(url.trimmed(), QUrl::StrictMode));
}
