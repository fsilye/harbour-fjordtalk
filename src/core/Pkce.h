// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// Mirrors the SSO code-exchange challenge of Mattermost Mobile
// (app/utils/saml_challenge.ts, Copyright (c) 2015-present Mattermost, Inc.,
// Apache-2.0), which is modelled after RFC 7636 (PKCE).

#ifndef FJORDTALK_PKCE_H
#define FJORDTALK_PKCE_H

#include <QByteArray>
#include <QString>

struct PkceChallenge
{
    QString state;
    QString verifier;
    QString challenge;
};

namespace Pkce {

// Base64url without padding, as RFC 7636 requires.
QString base64Url(const QByteArray &data);

// S256 code challenge for a verifier.
QString s256(const QString &verifier);

// A fresh random state, verifier (64 random bytes) and matching challenge.
PkceChallenge create();

} // namespace Pkce

#endif // FJORDTALK_PKCE_H
