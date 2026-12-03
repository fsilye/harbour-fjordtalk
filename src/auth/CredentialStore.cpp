// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "CredentialStore.h"

#include <QSettings>

namespace {

const QString ServerKey = QStringLiteral("session/server");
const QString TokenKey = QStringLiteral("session/token");
const QString SsoStateKey = QStringLiteral("sso/state");
const QString SsoVerifierKey = QStringLiteral("sso/verifier");

} // namespace

QString CredentialStore::server() const
{
    return QSettings().value(ServerKey).toString();
}

QString CredentialStore::token() const
{
    return QSettings().value(TokenKey).toString();
}

void CredentialStore::saveServer(const QString &server)
{
    QSettings().setValue(ServerKey, server);
}

void CredentialStore::saveToken(const QString &token)
{
    QSettings().setValue(TokenKey, token);
}

void CredentialStore::forgetToken()
{
    QSettings().remove(TokenKey);
}

PkceChallenge CredentialStore::ssoChallenge() const
{
    QSettings settings;
    PkceChallenge challenge;
    challenge.state = settings.value(SsoStateKey).toString();
    challenge.verifier = settings.value(SsoVerifierKey).toString();
    return challenge;
}

void CredentialStore::saveSsoChallenge(const PkceChallenge &challenge)
{
    QSettings settings;
    settings.setValue(SsoStateKey, challenge.state);
    settings.setValue(SsoVerifierKey, challenge.verifier);
}

void CredentialStore::forgetSsoChallenge()
{
    QSettings settings;
    settings.remove(SsoStateKey);
    settings.remove(SsoVerifierKey);
}
