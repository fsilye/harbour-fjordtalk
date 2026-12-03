// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// SSO login URLs and callback parsing, following Mattermost Mobile
// (app/screens/sso, Copyright (c) 2015-present Mattermost, Inc., Apache-2.0).

#ifndef FJORDTALK_SSO_H
#define FJORDTALK_SSO_H

#include "Pkce.h"

#include <QString>
#include <QUrl>

// What the server sends back to mmauth://callback after an SSO login.
// Newer servers send a one-time login code that is exchanged for a session
// token; older servers send the token directly.
struct SsoCallback
{
    QString server;    // "srv" - the server that issued the callback
    QString loginCode; // "login_code"
    QString token;     // "MMAUTHTOKEN"
    QString csrf;      // "MMCSRF"
};

namespace Sso {

// The redirect target Mattermost servers accept for mobile apps by default
// (NativeAppSettings.AppCustomURLSchemes).
QString redirectUrl();

bool isKnownProvider(const QString &provider);

// Login page for a provider, carrying the redirect and the PKCE challenge.
QUrl loginUrl(const QUrl &server, const QString &provider, const PkceChallenge &pkce);

bool isCallback(const QUrl &url);

SsoCallback parseCallback(const QUrl &url);

} // namespace Sso

#endif // FJORDTALK_SSO_H
