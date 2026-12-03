// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CREDENTIALSTORE_H
#define FJORDTALK_CREDENTIALSTORE_H

#include "core/Pkce.h"

#include <QString>

// Remembers the last server and the session token between app starts.
// Stored in the app's private settings file, which Sailjail keeps away
// from other apps.
class CredentialStore
{
public:
    QString server() const;
    QString token() const;

    void saveServer(const QString &server);
    void saveToken(const QString &token);
    void forgetToken();

    // The PKCE challenge of an SSO login in progress. Kept on disk so the
    // login can finish even if the app is restarted while the user is in
    // the web browser.
    PkceChallenge ssoChallenge() const;
    void saveSsoChallenge(const PkceChallenge &challenge);
    void forgetSsoChallenge();
};

#endif // FJORDTALK_CREDENTIALSTORE_H
