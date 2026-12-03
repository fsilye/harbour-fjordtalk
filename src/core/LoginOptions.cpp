// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "LoginOptions.h"

#include <QStringList>
#include <QVariantMap>

namespace {

bool flag(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString() == QLatin1String("true");
}

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

QString labelOr(const QString &custom, const char *fallback)
{
    return custom.isEmpty() ? QString::fromLatin1(fallback) : custom;
}

// Before server 7.6 Google, Office 365 and OpenID also needed a license.
bool oauthAllowed(const QJsonObject &config, const QJsonObject &license, const char *licenseKey)
{
    if (isMinimumVersion(text(config, "Version"), 7, 6))
        return true;
    return flag(license, "IsLicensed") && (!licenseKey || flag(license, licenseKey));
}

QList<SsoProvider> ssoProviders(const QJsonObject &config, const QJsonObject &license)
{
    QList<SsoProvider> list;
    if (flag(config, "EnableSaml") && flag(license, "IsLicensed") && flag(license, "SAML"))
        list.append(SsoProvider{QStringLiteral("saml"), labelOr(text(config, "SamlLoginButtonText"), "SAML")});
    if (flag(config, "EnableSignUpWithGitLab"))
        list.append(SsoProvider{QStringLiteral("gitlab"), QStringLiteral("GitLab")});
    if (flag(config, "EnableSignUpWithGoogle") && oauthAllowed(config, license, nullptr))
        list.append(SsoProvider{QStringLiteral("google"), QStringLiteral("Google")});
    if (flag(config, "EnableSignUpWithOffice365") && oauthAllowed(config, license, "Office365OAuth"))
        list.append(SsoProvider{QStringLiteral("office365"), QStringLiteral("Entra ID")});
    if (flag(config, "EnableSignUpWithOpenId") && oauthAllowed(config, license, nullptr))
        list.append(SsoProvider{QStringLiteral("openid"), labelOr(text(config, "OpenIdButtonText"), "Open ID")});
    return list;
}

} // namespace

LoginOptions LoginOptions::fromServer(const QJsonObject &config, const QJsonObject &license)
{
    LoginOptions options;
    options.emailEnabled = flag(config, "EnableSignInWithEmail");
    options.usernameEnabled = flag(config, "EnableSignInWithUsername");
    options.ldapEnabled = flag(license, "IsLicensed") && flag(config, "EnableLdap")
                          && flag(license, "LDAP");
    options.ldapFieldName = text(config, "LdapLoginFieldName");
    options.sso = ssoProviders(config, license);
    options.ssoInExternalBrowser = flag(config, "MobileExternalBrowser");
    return options;
}

bool LoginOptions::hasLoginForm() const
{
    return emailEnabled || usernameEnabled || ldapEnabled;
}

QVariantList LoginOptions::ssoVariantList() const
{
    QVariantList list;
    for (const SsoProvider &provider : sso) {
        QVariantMap entry;
        entry.insert(QStringLiteral("id"), provider.id);
        entry.insert(QStringLiteral("label"), provider.label);
        list.append(entry);
    }
    return list;
}

bool isMinimumVersion(const QString &version, int major, int minor)
{
    const QStringList parts = version.split(QLatin1Char('.'));
    const int actualMajor = parts.value(0).toInt();
    const int actualMinor = parts.value(1).toInt();
    return actualMajor > major || (actualMajor == major && actualMinor >= minor);
}
