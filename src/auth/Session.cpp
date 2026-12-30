// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Session.h"
#include "core/ServerUrl.h"
#include "models/AccountsModel.h"
#include "network/ApiClient.h"

#include <QDateTime>
#include <QStringList>
#include <QUuid>

namespace {

const QString ConfigPath = QStringLiteral("/api/v4/config/client?format=old");
const QString LicensePath = QStringLiteral("/api/v4/license/client?format=old");
const QString LoginPath = QStringLiteral("/api/v4/users/login");
const QString CodeExchangePath = QStringLiteral("/api/v4/users/login/sso/code-exchange");
const QString CurrentUserPath = QStringLiteral("/api/v4/users/me");
const QString LogoutPath = QStringLiteral("/api/v4/users/logout");

const int HttpUnauthorized = 401;
// How long an SSO login in the web browser may take.
const qint64 SsoAnswerMs = 30 * 60 * 1000;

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

// What is known about the user before /users/me has answered.
QJsonObject userStub(const Account &account)
{
    QJsonObject user;
    user.insert(QStringLiteral("id"), account.userId);
    user.insert(QStringLiteral("username"), account.username);
    return user;
}

QString newAccountId()
{
    return QUuid::createUuid().toString().mid(1, 36); // without braces
}

} // namespace

Session::Session(ApiClient *api, AccountsModel *accounts, QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_loginApi(new ApiClient(this))
    , m_accounts(accounts)
{
}

QString Session::serverUrl() const
{
    return m_loginApi->server().toString();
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

QString Session::lastLoginId() const
{
    return m_accounts->forServer(serverUrl()).loginId;
}

QVariantList Session::ssoProviders() const
{
    return m_options.ssoVariantList();
}

bool Session::ssoInBrowser() const
{
    return m_options.ssoInExternalBrowser;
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

QString Session::userId() const
{
    return stringValue(m_user, "id");
}

QString Session::accountServer() const
{
    return m_accounts->find(m_accountId).server;
}

QString Session::accountSiteName() const
{
    return m_accounts->find(m_accountId).displayName();
}

void Session::restore()
{
    const Account active = m_accounts->find(m_accounts->activeId());
    const Account other = m_accounts->firstLoggedIn();
    if (active.loggedIn())
        switchTo(active.id);
    else if (other.isValid())
        switchTo(other.id);
    else if (active.isValid())
        connectToServer(active.server);
}

void Session::connectToServer(const QString &address)
{
    const QUrl server = ServerUrl::normalize(address);
    if (!server.isValid()) {
        setErrorText(tr("Please enter a valid server URL."));
        return;
    }
    m_serverReady = false;
    m_loginApi->setServer(server);
    m_loginApi->setToken(QString());
    emit serverChanged();
    fetchConfig();
}

void Session::beginAddServer()
{
    m_loginApi->setServer(QUrl());
    m_loginApi->setToken(QString());
    m_serverReady = false;
    m_options = LoginOptions();
    m_siteName.clear();
    setErrorText(QString());
    emit serverChanged();
}

void Session::fetchConfig()
{
    setBusy(true);
    setErrorText(QString());
    m_loginApi->get(ConfigPath, [this](const ApiResponse &response) { onConfigReply(response); });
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
    m_loginApi->get(LicensePath, [this, config](const ApiResponse &license) {
        applyServerInfo(config, license.ok() ? license.json.object() : QJsonObject());
    });
}

void Session::applyServerInfo(const QJsonObject &config, const QJsonObject &license)
{
    m_options = LoginOptions::fromServer(config, license);
    m_siteName = stringValue(config, "SiteName");
    m_serverReady = true;
    setBusy(false);
    emit serverChanged();
}

void Session::login(const QString &loginId, const QString &password, const QString &mfaToken)
{
    if (!m_serverReady || m_busy)
        return;
    setBusy(true);
    setErrorText(QString());
    m_pendingLoginId = loginId.trimmed();
    const bool mfaSupplied = !mfaToken.isEmpty();
    m_loginApi->post(LoginPath, loginBody(m_pendingLoginId, password, mfaToken),
                     [this, mfaSupplied](const ApiResponse &response) {
                         onLoginReply(response, mfaSupplied);
                     });
}

void Session::onLoginReply(const ApiResponse &response, bool mfaSupplied)
{
    if (response.ok() && !response.token.isEmpty()) {
        finishLogin(QString::fromUtf8(response.token), response.json.object());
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
    m_store.saveSsoChallenge(m_pkce, serverUrl());
    qWarning("sso: login started");
    return Sso::loginUrl(m_loginApi->server(), provider, m_pkce).toString(QUrl::FullyEncoded);
}

bool Session::isSsoCallback(const QString &url) const
{
    return Sso::isCallback(QUrl(url));
}

void Session::completeSso(const QString &url)
{
    if (!isSsoCallback(url))
        return;
    if (m_busy) {
        qWarning("sso: an answer came while busy, not used");
        return;
    }
    const SsoCallback callback = Sso::parseCallback(QUrl(url));
    // Only what kind of answer came, never the address: it holds the code.
    qWarning("sso: answer with %s, login going on %d",
             !callback.loginCode.isEmpty() ? "a login code"
                                           : (!callback.token.isEmpty() ? "a token" : "nothing"),
             pendingChallenge().verifier.isEmpty() ? 0 : 1);
    const QString ssoServer = m_store.ssoServer();
    if (!ssoServer.isEmpty()) // the server the SSO login was started for
        m_loginApi->setServer(ServerUrl::normalize(ssoServer));
    m_pendingLoginId.clear();
    setErrorText(QString());
    if (!callback.server.isEmpty() && !ServerUrl::sameServer(callback.server, serverUrl()))
        fail(tr("Login failed: the reply came from a different server."));
    else if (!callback.loginCode.isEmpty())
        exchangeLoginCode(callback.loginCode);
    else if (!callback.token.isEmpty()) {
        // Servers without login codes: the token comes in the address. Any
        // app can open an mmauth:// address, and one with a token would log
        // FjordTalk in to someone else's account: only while an SSO login
        // FjordTalk started is going on (at most 30 minutes), and once. A
        // login code needs no such check: it is only of use with this
        // login's PKCE verifier.
        const qint64 started = m_store.ssoStartedAt();
        const qint64 age = QDateTime::currentMSecsSinceEpoch() - started;
        const bool pending = !pendingChallenge().verifier.isEmpty();
        m_pkce = PkceChallenge();
        m_store.forgetSsoChallenge();
        if (!pending || started <= 0 || age < 0 || age > SsoAnswerMs) {
            qWarning("sso: a token answer came without a login going on (pending %d, age %lld s)",
                     pending ? 1 : 0, static_cast<long long>(started > 0 ? age / 1000 : -1));
            fail(tr("Your login attempt failed. Please try again."));
            return;
        }
        verifyLogin(callback.token);
    }
    else
        fail(tr("Your login attempt failed. Please try again."));
}

// The challenge from this run, or the saved one if the app was restarted
// while the user was logging in in the web browser.
PkceChallenge Session::pendingChallenge() const
{
    return m_pkce.verifier.isEmpty() ? m_store.ssoChallenge() : m_pkce;
}

void Session::exchangeLoginCode(const QString &loginCode)
{
    setBusy(true);
    const PkceChallenge challenge = pendingChallenge();
    m_pkce = PkceChallenge();
    m_store.forgetSsoChallenge();
    m_loginApi->post(CodeExchangePath, codeExchangeBody(loginCode, challenge),
                     [this](const ApiResponse &response) {
                         const QString token = stringValue(response.json.object(), "token");
                         if (response.ok() && !token.isEmpty())
                             verifyLogin(token);
                         else {
                             qWarning("sso: the server did not take the login code (HTTP %d)", response.status);
                             fail(response.error.message);
                         }
                     });
}

// After SSO: load the user the token belongs to.
void Session::verifyLogin(const QString &token)
{
    setBusy(true);
    m_loginApi->setToken(token);
    m_loginApi->get(CurrentUserPath, [this, token](const ApiResponse &response) {
        if (response.ok()) {
            finishLogin(token, response.json.object());
            return;
        }
        qWarning("sso: the server did not take the token (HTTP %d)", response.status);
        m_loginApi->setToken(QString());
        fail(response.error.message);
    });
}

// Saves the account for the login server (one per server) and chats on it.
void Session::finishLogin(const QString &token, const QJsonObject &user)
{
    Account account = m_accounts->forServer(serverUrl());
    if (!account.isValid()) {
        account.id = newAccountId();
        account.server = serverUrl();
    }
    if (!m_siteName.isEmpty())
        account.siteName = m_siteName;
    account.username = stringValue(user, "username");
    account.userId = stringValue(user, "id");
    if (!m_pendingLoginId.isEmpty())
        account.loginId = m_pendingLoginId;
    account.token = token;
    m_accounts->upsert(account);
    m_loginApi->setToken(QString());
    setBusy(false);
    activate(account.id, user);
}

void Session::switchTo(const QString &accountId)
{
    const Account account = m_accounts->find(accountId);
    if (!account.isValid())
        return;
    if (!account.loggedIn()) {
        connectToServer(account.server);
        return;
    }
    activate(accountId, userStub(account));
    verifyActive();
}

void Session::activate(const QString &accountId, const QJsonObject &user)
{
    const Account account = m_accounts->find(accountId);
    m_api->setServer(QUrl(account.server));
    m_api->setToken(account.token);
    m_accountId = accountId;
    m_user = user;
    m_accounts->setActive(accountId);
    setErrorText(QString());
    setLoggedIn(true);
    emit accountChanged();
}

// A saved token may have expired or been revoked on the server.
void Session::verifyActive()
{
    const QString accountId = m_accountId;
    m_api->get(CurrentUserPath, [this, accountId](const ApiResponse &response) {
        onActiveVerified(response, accountId);
    });
}

void Session::onActiveVerified(const ApiResponse &response, const QString &accountId)
{
    if (accountId != m_accountId)
        return;
    if (response.status == HttpUnauthorized) {
        expire(accountId);
        return;
    }
    if (!response.ok())
        return; // offline: keep the account, the lists show the error
    m_user = response.json.object();
    Account account = m_accounts->find(accountId);
    account.username = stringValue(m_user, "username");
    account.userId = stringValue(m_user, "id");
    m_accounts->upsert(account);
}

void Session::expire(const QString &accountId)
{
    const Account account = m_accounts->find(accountId);
    m_accounts->forgetToken(accountId);
    leaveAccount();
    if (!m_loggedIn)
        connectToServer(account.server);
    setErrorText(tr("You have been logged out of %1. Please log in again.")
                     .arg(account.displayName()));
}

// Moves on to another logged-in account, or to the login page.
void Session::leaveAccount()
{
    m_user = QJsonObject();
    m_accountId.clear();
    m_api->setToken(QString());
    const Account other = m_accounts->firstLoggedIn();
    if (other.isValid()) {
        switchTo(other.id);
        return;
    }
    setLoggedIn(false);
    emit accountChanged();
}

void Session::logout()
{
    logoutAccount(m_accountId);
}

void Session::logoutAccount(const QString &accountId)
{
    const Account account = m_accounts->find(accountId);
    if (!account.loggedIn())
        return;
    sendLogout(accountId);
    m_accounts->forgetToken(accountId);
    if (accountId != m_accountId)
        return; // the server lists follow AccountsModel by themselves
    leaveAccount();
    if (!m_loggedIn)
        connectToServer(account.server); // ready to log in again
}

void Session::logoutAll()
{
    for (const Account &account : m_accounts->loggedInAccounts()) {
        if (account.id != m_accountId)
            logoutAccount(account.id);
    }
    logout();
}

// Ends the session on the server too, with a client of its own because the
// account may not be the active one.
void Session::sendLogout(const QString &accountId)
{
    const Account account = m_accounts->find(accountId);
    auto *client = new ApiClient(this);
    client->setServer(QUrl(account.server));
    client->setToken(account.token);
    client->post(LogoutPath, QJsonObject(),
                 [client](const ApiResponse &) { client->deleteLater(); });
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
