// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_ACCOUNT_H
#define FJORDTALK_ACCOUNT_H

#include <QString>
#include <QUrl>

// A Mattermost server the user has logged in to. The token is empty after
// logging out; the server stays saved for a quicker login next time.
struct Account
{
    QString id;       // generated, stable
    QString server;   // normalised address, e.g. "https://chat.example.com"
    QString siteName; // the server's SiteName
    QString username;
    QString userId;
    QString loginId;  // what the user typed to log in (email or username)
    QString token;    // session token; empty when logged out

    bool isValid() const { return !id.isEmpty(); }
    bool loggedIn() const { return !token.isEmpty(); }
    // The site name, or the host when the server has none.
    QString displayName() const
    {
        return siteName.isEmpty() ? QUrl(server).host() : siteName;
    }
};

#endif // FJORDTALK_ACCOUNT_H
