// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Session.h"
#include "core/ServerUrl.h"
#include "network/ApiClient.h"

#include <QStringList>

namespace {

const QString ConfigPath = QStringLiteral("/api/v4/config/client?format=old");
const QString LicensePath = QStringLiteral("/api/v4/license/client?format=old");
const QString LoginPath = QStringLiteral("/api/v4/users/login");
const QString CodeExchangePath = QStringLiteral("/api/v4/users/login/sso/code-exchange");
const QString CurrentUserPath = QStringLiteral("/api/v4/users/me");
const QString LogoutPath = QStringLiteral("/api/v4/users/logout");

const int HttpUnauthorized = 401;

QString stringValue(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

QJsonObject loginBody(const QString &loginId, const QString &password, const QString &mfaToken)
{
    QJsonObject body;
    body.insert(QStringLiteral("login_id"), loginId);
    body.insert(QStringLiteral("password"), password);
    if (!mfaToken.isEmpty())
        body.insert(QStringLiteral("token"), mfaToken);
    return body;
}

QJsonObject codeExchangeBody(const QString &loginCode, const PkceChallenge &pkce)
{
    QJsonObject body;
    body.insert(QStringLiteral("login_code"), loginCode);
    body.insert(QStringLiteral("code_verifier"), pkce.verifier);
    body.insert(QStringLiteral("state"), pkce.state);
    return body;
}

} // namespace

Session::Session(ApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
}

QString Session::serverUrl() const
{
    return m_api->server().toString();
}

QString Session::siteName() const
{
    return m_siteName;
}

bool Session::serverReady() const
{
    return m_serverReady;
}

bool Session::hasLoginForm() const
{
    return m_options.hasLoginForm();
}

// "Email, Username or AD/LDAP Username", like the Mattermost Mobile login form.
QString Session::loginHint() const
{
    QStringList fields;
    if (m_options.emailEnabled)
        fields.append(tr("Email"));
    if (m_options.usernameEnabled)
        fields.append(tr("Username"));
    if (m_options.ldapEnabled)
        fields.append(m_options.ldapFieldName.isEmpty() ? tr("AD/LDAP Username")
                                                        : m_options.ldapFieldName);
    if (fields.size() < 2)
        return fields.value(0);
    const QString last = fields.takeLast();
    return tr("%1 or %2").arg(fields.join(QStringLiteral(", ")), last);
}

QVariantList Session::ssoProviders() const
{
    return m_options.ssoVariantList();
}

bool Session::ssoInBrowser() const
{
    return m_ssoInBrowser;
}

void Session::setSsoInBrowser(bool inBrowser)
{
    if (m_ssoInBrowser == inBrowser)
        return;
    m_ssoInBrowser = inBrowser;
    emit ssoInBrowserChanged();
}

bool Session::busy() const
{
    return m_busy;
}

QString Session::errorText() const
{
    return m_errorText;
}

bool Session::loggedIn() const
{
    return m_loggedIn;
}

QString Session::userName() const
{
    return stringValue(m_user, "username");
}

void Session::restore()
{
    const QUrl server = ServerUrl::normalize(m_credentials.server());
    if (!server.isValid())
        return;
    m_api->setServer(server);
    emit serverChanged();
    const QString token = m_credentials.token();
    if (token.isEmpty())
        fetchConfig();
    else
        startSession(token);
}

void Session::connectToServer(const QString &address)
{
    const QUrl server = ServerUrl::normalize(address);
    if (!server.isValid()) {
        setErrorText(tr("Please enter a valid server URL."));
        return;
    }
    m_serverReady = false;
    m_api->setServer(server);
    m_api->setToken(QString());
    emit serverChanged();
    fetchConfig();
}

void Session::fetchConfig()
{
    setBusy(true);
    setErrorText(QString());
    m_api->get(ConfigPath, [this](const ApiResponse &response) { onConfigReply(response); });
}

void Session::onConfigReply(const ApiResponse &response)
{
    const QJsonObject config = response.json.object();
    if (!response.ok()) {
        fail(tr("Cannot connect to the server: %1").arg(response.error.message));
        return;
    }
    if (!config.contains(QStringLiteral("Version"))) {
        fail(tr("This does not look like a Mattermost server."));
        return;
    }
    m_api->get(LicensePath, [this, config](const ApiResponse &license) {
        applyServerInfo(config, license.ok() ? license.json.object() : QJsonObject());
    });
}

void Session::applyServerInfo(const QJsonObject &config, const QJsonObject &license)
{
    m_options = LoginOptions::fromServer(config, license);
    m_siteName = stringValue(config, "SiteName");
    m_serverReady = true;
    m_credentials.saveServer(serverUrl());
    setSsoInBrowser(m_options.ssoInExternalBrowser);
    setBusy(false);
    emit serverChanged();
}

void Session::login(const QString &loginId, const QString &password, const QString &mfaToken)
{
    if (!m_serverReady || m_busy)
        return;
    setBusy(true);
    setErrorText(QString());
    const bool mfaSupplied = !mfaToken.isEmpty();
    m_api->post(LoginPath, loginBody(loginId.trimmed(), password, mfaToken),
                [this, mfaSupplied](const ApiResponse &response) {
                    onLoginReply(response, mfaSupplied);
                });
}

void Session::onLoginReply(const ApiResponse &response, bool mfaSupplied)
{
    if (response.ok() && !response.token.isEmpty()) {
        m_user = response.json.object();
        finishLogin(QString::fromUtf8(response.token));
        return;
    }
    if (response.error.isMfaRequired() && !mfaSupplied) {
        setBusy(false);
        emit mfaRequired();
        return;
    }
    fail(response.error.message);
}

QString Session::ssoLoginUrl(const QString &provider)
{
    if (!m_serverReady || !Sso::isKnownProvider(provider))
        return QString();
    m_pkce = Pkce::create();
    m_credentials.saveSsoChallenge(m_pkce);
    return Sso::loginUrl(m_api->server(), provider, m_pkce).toString(QUrl::FullyEncoded);
}

bool Session::isSsoCallback(const QString &url) const
{
    return Sso::isCallback(QUrl(url));
}

void Session::completeSso(const QString &url)
{
    if (!isSsoCallback(url) || m_loggedIn)
        return;
    const SsoCallback callback = Sso::parseCallback(QUrl(url));
    setErrorText(QString());
    if (!callback.server.isEmpty() && !ServerUrl::sameServer(callback.server, serverUrl()))
        fail(tr("Login failed: the reply came from a different server."));
    else if (!callback.loginCode.isEmpty())
        exchangeLoginCode(callback.loginCode);
    else if (!callback.token.isEmpty())
        startSession(callback.token);
    else
        fail(tr("Your login attempt failed. Please try again."));
}

// The challenge from this run, or the saved one if the app was restarted
// while the user was logging in in the web browser.
PkceChallenge Session::pendingChallenge() const
{
    return m_pkce.verifier.isEmpty() ? m_credentials.ssoChallenge() : m_pkce;
}

void Session::exchangeLoginCode(const QString &loginCode)
{
    setBusy(true);
    const PkceChallenge challenge = pendingChallenge();
    m_pkce = PkceChallenge();
    m_credentials.forgetSsoChallenge();
    m_api->post(CodeExchangePath, codeExchangeBody(loginCode, challenge),
                [this](const ApiResponse &response) {
                    const QString token = stringValue(response.json.object(), "token");
                    if (response.ok() && !token.isEmpty())
                        startSession(token);
                    else
                        fail(response.error.message);
                });
}

void Session::startSession(const QString &token)
{
    setBusy(true);
    m_api->setToken(token);
    m_api->get(CurrentUserPath, [this, token](const ApiResponse &response) {
        onCurrentUser(response, token);
    });
}

void Session::onCurrentUser(const ApiResponse &response, const QString &token)
{
    if (response.ok()) {
        m_user = response.json.object();
        finishLogin(token);
        return;
    }
    m_api->setToken(QString());
    if (response.status == HttpUnauthorized)
        m_credentials.forgetToken();
    fail(response.error.message);
    fetchConfig();
}

void Session::finishLogin(const QString &token)
{
    m_api->setToken(token);
    m_credentials.saveToken(token);
    setBusy(false);
    setLoggedIn(true);
}

void Session::logout()
{
    m_api->post(LogoutPath, QJsonObject(), [](const ApiResponse &) {});
    m_api->setToken(QString());
    m_credentials.forgetToken();
    m_user = QJsonObject();
    setLoggedIn(false);
}

void Session::fail(const QString &message)
{
    setBusy(false);
    setErrorText(message.isEmpty() ? tr("Something went wrong. Please try again.") : message);
}

void Session::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void Session::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}

void Session::setLoggedIn(bool loggedIn)
{
    if (m_loggedIn == loggedIn)
        return;
    m_loggedIn = loggedIn;
    emit loggedInChanged();
}
