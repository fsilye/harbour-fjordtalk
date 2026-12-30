// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_ACCOUNTSTORE_H
#define FJORDTALK_ACCOUNTSTORE_H

#include "Account.h"
#include "core/Pkce.h"

#include <QList>
#include <QString>

// The saved servers, their session tokens and the SSO login in progress,
// in settings.conf in the app's private config folder
// (~/.config/io.github.fsilye/harbour-fjordtalk/). Sailjail only lets the
// app write inside that folder - QSettings' default file next to it cannot
// be written. The class keeps no state: every call reads or writes the file.
class AccountStore
{
public:
    static QString settingsPath();

    QList<Account> accounts() const;
    void saveAccounts(const QList<Account> &accounts);
    QString activeId() const;
    void saveActiveId(const QString &id);

    // The PKCE challenge and server of an SSO login in progress. Kept on
    // disk so the login can finish even if the app is restarted while the
    // user is in the web browser.
    PkceChallenge ssoChallenge() const;
    QString ssoServer() const;
    // When the SSO login started (ms since 1970); 0 without one.
    qint64 ssoStartedAt() const;
    void saveSsoChallenge(const PkceChallenge &challenge, const QString &server);
    void forgetSsoChallenge();
};

#endif // FJORDTALK_ACCOUNTSTORE_H
