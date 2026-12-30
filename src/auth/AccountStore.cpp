// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "AccountStore.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QStandardPaths>

namespace {

const QString AccountsKey = QStringLiteral("accounts");
const QString ActiveKey = QStringLiteral("active/account");
const QString SsoStateKey = QStringLiteral("sso/state");
const QString SsoVerifierKey = QStringLiteral("sso/verifier");
const QString SsoServerKey = QStringLiteral("sso/server");
const QString SsoStartedKey = QStringLiteral("sso/started");

QString text(const QSettings &settings, const char *key)
{
    return settings.value(QLatin1String(key)).toString();
}

Account readAccount(const QSettings &settings)
{
    Account account;
    account.id = text(settings, "id");
    account.server = text(settings, "server");
    account.siteName = text(settings, "siteName");
    account.username = text(settings, "username");
    account.userId = text(settings, "userId");
    account.loginId = text(settings, "loginId");
    account.token = text(settings, "token");
    return account;
}

void writeAccount(QSettings &settings, const Account &account)
{
    settings.setValue(QStringLiteral("id"), account.id);
    settings.setValue(QStringLiteral("server"), account.server);
    settings.setValue(QStringLiteral("siteName"), account.siteName);
    settings.setValue(QStringLiteral("username"), account.username);
    settings.setValue(QStringLiteral("userId"), account.userId);
    settings.setValue(QStringLiteral("loginId"), account.loginId);
    settings.setValue(QStringLiteral("token"), account.token);
}

} // namespace

QString AccountStore::settingsPath()
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(folder);
    // The file holds the login tokens: only the user may read it, as
    // Mattermost Mobile keeps them encrypted (MMSA-2026-00795). The file is
    // made before QSettings writes it, which keeps its permissions.
    const QString path = folder + QStringLiteral("/settings.conf");
    const QFile::Permissions own = QFile::ReadOwner | QFile::WriteOwner;
    QFile file(path);
    if (!file.exists() && file.open(QIODevice::WriteOnly))
        file.close();
    if (file.permissions() != own)
        file.setPermissions(own);
    return path;
}

QList<Account> AccountStore::accounts() const
{
    QSettings settings(settingsPath(), QSettings::IniFormat);
    QList<Account> accounts;
    const int count = settings.beginReadArray(AccountsKey);
    for (int i = 0; i < count; ++i) {
        settings.setArrayIndex(i);
        accounts.append(readAccount(settings));
    }
    settings.endArray();
    return accounts;
}

void AccountStore::saveAccounts(const QList<Account> &accounts)
{
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.remove(AccountsKey);
    settings.beginWriteArray(AccountsKey, accounts.size());
    for (int i = 0; i < accounts.size(); ++i) {
        settings.setArrayIndex(i);
        writeAccount(settings, accounts.at(i));
    }
    settings.endArray();
}

QString AccountStore::activeId() const
{
    return QSettings(settingsPath(), QSettings::IniFormat).value(ActiveKey).toString();
}

void AccountStore::saveActiveId(const QString &id)
{
    QSettings(settingsPath(), QSettings::IniFormat).setValue(ActiveKey, id);
}

PkceChallenge AccountStore::ssoChallenge() const
{
    QSettings settings(settingsPath(), QSettings::IniFormat);
    PkceChallenge challenge;
    challenge.state = settings.value(SsoStateKey).toString();
    challenge.verifier = settings.value(SsoVerifierKey).toString();
    return challenge;
}

QString AccountStore::ssoServer() const
{
    return QSettings(settingsPath(), QSettings::IniFormat).value(SsoServerKey).toString();
}

void AccountStore::saveSsoChallenge(const PkceChallenge &challenge, const QString &server)
{
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue(SsoStateKey, challenge.state);
    settings.setValue(SsoVerifierKey, challenge.verifier);
    settings.setValue(SsoServerKey, server);
    settings.setValue(SsoStartedKey, QDateTime::currentMSecsSinceEpoch());
}

qint64 AccountStore::ssoStartedAt() const
{
    return QSettings(settingsPath(), QSettings::IniFormat).value(SsoStartedKey).toLongLong();
}

void AccountStore::forgetSsoChallenge()
{
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.remove(SsoStateKey);
    settings.remove(SsoVerifierKey);
    settings.remove(SsoServerKey);
    settings.remove(SsoStartedKey);
}
