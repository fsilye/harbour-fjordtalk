// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ServerUrl.h"

namespace {

QString withScheme(const QString &input)
{
    if (input.contains(QLatin1String("://")))
        return input;
    return QStringLiteral("https://") + input;
}

QString withoutTrailingSlashes(QString path)
{
    while (path.endsWith(QLatin1Char('/')))
        path.chop(1);
    return path;
}

bool isWebScheme(const QUrl &url)
{
    return url.scheme() == QLatin1String("https") || url.scheme() == QLatin1String("http");
}

} // namespace

QUrl ServerUrl::normalize(const QString &input)
{
    const QString trimmed = input.trimmed();
    if (trimmed.isEmpty())
        return QUrl();

    QUrl url(withScheme(trimmed), QUrl::TolerantMode);
    if (!url.isValid() || url.host().isEmpty() || !isWebScheme(url))
        return QUrl();

    url.setScheme(url.scheme().toLower());
    url.setHost(url.host().toLower());
    url.setPath(withoutTrailingSlashes(url.path()));
    url.setQuery(QString());
    url.setFragment(QString());
    return url;
}

QUrl ServerUrl::endpoint(const QUrl &server, const QString &path)
{
    return QUrl(server.toString(QUrl::FullyEncoded) + path);
}

bool ServerUrl::sameServer(const QString &a, const QString &b)
{
    const QUrl first = normalize(a);
    return first.isValid() && first == normalize(b);
}
