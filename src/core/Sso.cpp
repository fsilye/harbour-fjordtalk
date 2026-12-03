// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Sso.h"
#include "ServerUrl.h"

#include <QStringList>
#include <QUrlQuery>

namespace {

const QString Saml = QStringLiteral("saml");

const QStringList Providers = {
    Saml,
    QStringLiteral("gitlab"),
    QStringLiteral("google"),
    QStringLiteral("office365"),
    QStringLiteral("openid"),
};

QString providerPath(const QString &provider)
{
    if (provider == Saml)
        return QStringLiteral("/login/sso/saml");
    return QStringLiteral("/oauth/%1/mobile_login").arg(provider);
}

QString queryValue(const QUrlQuery &query, const char *key)
{
    return query.queryItemValue(QLatin1String(key), QUrl::FullyDecoded);
}

} // namespace

QString Sso::redirectUrl()
{
    return QStringLiteral("mmauth://callback");
}

bool Sso::isKnownProvider(const QString &provider)
{
    return Providers.contains(provider);
}

QUrl Sso::loginUrl(const QUrl &server, const QString &provider, const PkceChallenge &pkce)
{
    QUrl url = ServerUrl::endpoint(server, providerPath(provider));
    QUrlQuery query;
    if (provider == Saml)
        query.addQueryItem(QStringLiteral("action"), QStringLiteral("mobile"));
    query.addQueryItem(QStringLiteral("redirect_to"), redirectUrl());
    query.addQueryItem(QStringLiteral("state"), pkce.state);
    query.addQueryItem(QStringLiteral("code_challenge"), pkce.challenge);
    query.addQueryItem(QStringLiteral("code_challenge_method"), QStringLiteral("S256"));
    url.setQuery(query);
    return url;
}

bool Sso::isCallback(const QUrl &url)
{
    return url.toString(QUrl::RemoveQuery | QUrl::StripTrailingSlash) == redirectUrl();
}

SsoCallback Sso::parseCallback(const QUrl &url)
{
    const QUrlQuery query(url);
    SsoCallback callback;
    callback.server = queryValue(query, "srv");
    callback.loginCode = queryValue(query, "login_code");
    callback.token = queryValue(query, "MMAUTHTOKEN");
    callback.csrf = queryValue(query, "MMCSRF");
    return callback;
}
