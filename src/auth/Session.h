// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// The login flow follows Mattermost Mobile (app/screens/login, app/screens/mfa,
// app/screens/sso; Copyright (c) 2015-present Mattermost, Inc., Apache-2.0):
// read the server's client config, log in with a password (asking for an MFA
// token when the server wants one) or through SSO, then load the user.

#ifndef FJORDTALK_SESSION_H
#define FJORDTALK_SESSION_H

#include "CredentialStore.h"
#include "core/LoginOptions.h"
#include "core/Pkce.h"
#include "core/Sso.h"

#include <QJsonObject>
#include <QObject>
#include <QVariantList>

class ApiClient;
struct ApiResponse;

class Session : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString serverUrl READ serverUrl NOTIFY serverChanged)
    Q_PROPERTY(QString siteName READ siteName NOTIFY serverChanged)
    Q_PROPERTY(bool serverReady READ serverReady NOTIFY serverChanged)
    Q_PROPERTY(bool hasLoginForm READ hasLoginForm NOTIFY serverChanged)
    Q_PROPERTY(QString loginHint READ loginHint NOTIFY serverChanged)
    Q_PROPERTY(QVariantList ssoProviders READ ssoProviders NOTIFY serverChanged)
    // SSO in the system web browser instead of inside the app. The server's
    // MobileExternalBrowser setting picks the default; the user may change it.
    Q_PROPERTY(bool ssoInBrowser READ ssoInBrowser WRITE setSsoInBrowser NOTIFY ssoInBrowserChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(bool loggedIn READ loggedIn NOTIFY loggedInChanged)
    Q_PROPERTY(QString userName READ userName NOTIFY loggedInChanged)

public:
    explicit Session(ApiClient *api, QObject *parent = nullptr);

    QString serverUrl() const;
    QString siteName() const;
    bool serverReady() const;
    bool hasLoginForm() const;
    QString loginHint() const;
    QVariantList ssoProviders() const;
    bool ssoInBrowser() const;
    void setSsoInBrowser(bool inBrowser);
    bool busy() const;
    QString errorText() const;
    bool loggedIn() const;
    QString userName() const;

    // Resumes the saved session, or reconnects to the last server.
    Q_INVOKABLE void restore();
    Q_INVOKABLE void connectToServer(const QString &address);
    Q_INVOKABLE void login(const QString &loginId, const QString &password,
                           const QString &mfaToken = QString());
    // Starts an SSO attempt and returns the page to open in the web view.
    Q_INVOKABLE QString ssoLoginUrl(const QString &provider);
    Q_INVOKABLE bool isSsoCallback(const QString &url) const;
    Q_INVOKABLE void logout();

public slots:
    // Finishes SSO from an mmauth://callback URL - from the in-app web view,
    // the system browser (via D-Bus) or the clipboard. Other URLs are ignored.
    void completeSso(const QString &url);

signals:
    void serverChanged();
    void ssoInBrowserChanged();
    void busyChanged();
    void errorTextChanged();
    void loggedInChanged();
    void mfaRequired();

private:
    void fetchConfig();
    void onConfigReply(const ApiResponse &response);
    void applyServerInfo(const QJsonObject &config, const QJsonObject &license);
    void onLoginReply(const ApiResponse &response, bool mfaSupplied);
    void exchangeLoginCode(const QString &loginCode);
    PkceChallenge pendingChallenge() const;
    void startSession(const QString &token);
    void onCurrentUser(const ApiResponse &response, const QString &token);
    void finishLogin(const QString &token);
    void fail(const QString &message);
    void setBusy(bool busy);
    void setErrorText(const QString &text);
    void setLoggedIn(bool loggedIn);

    ApiClient *m_api;
    CredentialStore m_credentials;
    LoginOptions m_options;
    PkceChallenge m_pkce;
    QJsonObject m_user;
    QString m_siteName;
    QString m_errorText;
    bool m_serverReady = false;
    bool m_busy = false;
    bool m_loggedIn = false;
    bool m_ssoInBrowser = false;
};

#endif // FJORDTALK_SESSION_H
