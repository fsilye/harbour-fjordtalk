// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// The login flow follows Mattermost Mobile (app/screens/login, app/screens/mfa,
// app/screens/sso; Copyright (c) 2015-present Mattermost, Inc., Apache-2.0):
// read the server's client config, log in with a password (asking for an MFA
// token when the server wants one) or through SSO, then load the user.

#ifndef FJORDTALK_SESSION_H
#define FJORDTALK_SESSION_H

#include "AccountStore.h"
#include "core/LoginOptions.h"
#include "core/Pkce.h"
#include "core/Sso.h"

#include <QJsonObject>
#include <QObject>
#include <QVariantList>

class AccountsModel;
class ApiClient;
struct ApiResponse;

// Two jobs:
// - The login flow for one server (serverUrl ... ssoInBrowser, login(),
//   SSO). It runs on its own ApiClient, so the account in use keeps working
//   while another server is being added.
// - The active account: the server the app chats on. Its server and token
//   are set on the shared ApiClient that all models use. Several accounts
//   can be logged in at once; switchTo() changes the active one at once and
//   checks the token in the background. accountChanged() is emitted
//   whenever the active account changes (login, switch, logout).
class Session : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString serverUrl READ serverUrl NOTIFY serverChanged)
    Q_PROPERTY(QString siteName READ siteName NOTIFY serverChanged)
    Q_PROPERTY(bool serverReady READ serverReady NOTIFY serverChanged)
    Q_PROPERTY(bool hasLoginForm READ hasLoginForm NOTIFY serverChanged)
    Q_PROPERTY(QString loginHint READ loginHint NOTIFY serverChanged)
    // What the user typed to log in to this server last time.
    Q_PROPERTY(QString lastLoginId READ lastLoginId NOTIFY serverChanged)
    Q_PROPERTY(QVariantList ssoProviders READ ssoProviders NOTIFY serverChanged)
    // SSO in the system web browser instead of inside the app, as the
    // server's MobileExternalBrowser setting says.
    Q_PROPERTY(bool ssoInBrowser READ ssoInBrowser NOTIFY serverChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(bool loggedIn READ loggedIn NOTIFY loggedInChanged)
    Q_PROPERTY(QString userName READ userName NOTIFY accountChanged)
    Q_PROPERTY(QString accountServer READ accountServer NOTIFY accountChanged)
    Q_PROPERTY(QString accountSiteName READ accountSiteName NOTIFY accountChanged)

public:
    Session(ApiClient *api, AccountsModel *accounts, QObject *parent = nullptr);

    QString serverUrl() const;
    QString siteName() const;
    bool serverReady() const;
    bool hasLoginForm() const;
    QString loginHint() const;
    QString lastLoginId() const;
    QVariantList ssoProviders() const;
    bool ssoInBrowser() const;
    bool busy() const;
    QString errorText() const;
    bool loggedIn() const;
    QString userName() const;
    QString userId() const;
    QString accountServer() const;
    QString accountSiteName() const;

    // At start: the last active account, another logged-in one, or the
    // login page for the last saved server.
    Q_INVOKABLE void restore();
    Q_INVOKABLE void connectToServer(const QString &address);
    // Starts the login flow for a new server, from an empty address.
    Q_INVOKABLE void beginAddServer();
    Q_INVOKABLE void login(const QString &loginId, const QString &password,
                           const QString &mfaToken = QString());
    // Starts an SSO attempt and returns the page to open in the web view.
    Q_INVOKABLE QString ssoLoginUrl(const QString &provider);
    Q_INVOKABLE bool isSsoCallback(const QString &url) const;
    // Chat on this account; a saved but logged-out one opens its login.
    Q_INVOKABLE void switchTo(const QString &accountId);
    Q_INVOKABLE void logout();
    Q_INVOKABLE void logoutAccount(const QString &accountId);
    // Out of every server, the active one last (the app lock PIN forgotten).
    Q_INVOKABLE void logoutAll();

public slots:
    // Finishes SSO from an mmauth://callback URL - from the in-app web view,
    // the system browser (via D-Bus) or the clipboard. Other URLs are ignored.
    void completeSso(const QString &url);

signals:
    void serverChanged();
    void busyChanged();
    void errorTextChanged();
    void loggedInChanged();
    void accountChanged();
    void mfaRequired();

private:
    void fetchConfig();
    void onConfigReply(const ApiResponse &response);
    void applyServerInfo(const QJsonObject &config, const QJsonObject &license);
    void onLoginReply(const ApiResponse &response, bool mfaSupplied);
    void exchangeLoginCode(const QString &loginCode);
    PkceChallenge pendingChallenge() const;
    void verifyLogin(const QString &token);
    void finishLogin(const QString &token, const QJsonObject &user);
    void activate(const QString &accountId, const QJsonObject &user);
    void verifyActive();
    void onActiveVerified(const ApiResponse &response, const QString &accountId);
    void expire(const QString &accountId);
    void leaveAccount();
    void sendLogout(const QString &accountId);
    void fail(const QString &message);
    void setBusy(bool busy);
    void setErrorText(const QString &text);
    void setLoggedIn(bool loggedIn);

    ApiClient *m_api;      // the active account; shared with the models
    ApiClient *m_loginApi; // the login flow
    AccountsModel *m_accounts;
    AccountStore m_store;  // the SSO challenge
    LoginOptions m_options;
    PkceChallenge m_pkce;
    QJsonObject m_user;
    QString m_accountId;
    QString m_siteName;
    QString m_pendingLoginId;
    QString m_errorText;
    bool m_serverReady = false;
    bool m_busy = false;
    bool m_loggedIn = false;
};

#endif // FJORDTALK_SESSION_H
