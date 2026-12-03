// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// Follows loginOptions() in Mattermost Mobile (app/utils/server/index.ts,
// Copyright (c) 2015-present Mattermost, Inc., Apache-2.0).

#ifndef FJORDTALK_LOGINOPTIONS_H
#define FJORDTALK_LOGINOPTIONS_H

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QVariantList>

struct SsoProvider
{
    QString id;    // "saml", "gitlab", "google", "office365" or "openid"
    QString label; // text shown on the button
};

// Which ways of logging in a server offers, read from
// /api/v4/config/client and /api/v4/license/client.
struct LoginOptions
{
    bool emailEnabled = false;
    bool usernameEnabled = false;
    bool ldapEnabled = false;
    QString ldapFieldName;
    QList<SsoProvider> sso;
    bool ssoInExternalBrowser = false; // NativeAppSettings.MobileExternalBrowser

    static LoginOptions fromServer(const QJsonObject &config, const QJsonObject &license);

    bool hasLoginForm() const;

    // [{"id": "gitlab", "label": "GitLab"}, ...] for QML.
    QVariantList ssoVariantList() const;
};

// True when a "major.minor.patch" version is at least major.minor.
bool isMinimumVersion(const QString &version, int major, int minor);

#endif // FJORDTALK_LOGINOPTIONS_H
