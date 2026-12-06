// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "NextcloudAccount.h"
#include "AccountStore.h"
#include "core/Pkce.h"
#include "core/ServerUrl.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QUrlQuery>

namespace {

const QString AuthorizePath = QStringLiteral("/index.php/apps/oauth2/authorize");
const QString TokenPath = QStringLiteral("/index.php/apps/oauth2/api/v1/token");
const QString Group = QStringLiteral("nextcloud");
const int DefaultLifetimeSeconds = 3600;
const int ExpiryMarginSeconds = 60;

QString text(const QSettings &settings, const char *key)
{
    return settings.value(QLatin1String(key)).toString();
}

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

} // namespace

NextcloudAccount::NextcloudAccount(NextcloudClient *client, QObject *parent)
    : QObject(parent)
    , m_client(client)
{
    load();
}

bool NextcloudAccount::loggedIn() const
{
    return !m_refreshToken.isEmpty();
}

bool NextcloudAccount::busy() const
{
    return m_busy;
}

QString NextcloudAccount::errorText() const
{
    return m_errorText;
}

QUrl NextcloudAccount::server() const
{
    return m_server;
}

QString NextcloudAccount::serverText() const
{
    return m_server.toString();
}

QString NextcloudAccount::userId() const
{
    return m_userId;
}

QString NextcloudAccount::clientId() const
{
    return m_clientId;
}

QString NextcloudAccount::clientSecret() const
{
    return m_clientSecret;
}

QString NextcloudAccount::redirectUrl() const
{
    return QStringLiteral("fjordtalk://nextcloud");
}

QString NextcloudAccount::loginUrl(const QString &server, const QString &clientId,
                                   const QString &clientSecret)
{
    const QUrl url = ServerUrl::normalize(server);
    if (!url.isValid() || url.scheme() != QLatin1String("https")) {
        setErrorText(tr("Please enter a valid address that starts with https://."));
        return QString();
    }
    setErrorText(QString());
    m_server = url;
    m_clientId = clientId.trimmed();
    m_clientSecret = clientSecret.trimmed();
    m_state = Pkce::create().state;
    save(); // the app may be closed while the user is in the browser
    emit accountChanged();

    QUrlQuery query;
    query.addQueryItem(QStringLiteral("response_type"), QStringLiteral("code"));
    query.addQueryItem(QStringLiteral("client_id"), m_clientId);
    query.addQueryItem(QStringLiteral("redirect_uri"), redirectUrl());
    query.addQueryItem(QStringLiteral("state"), m_state);
    QUrl login = ServerUrl::endpoint(m_server, AuthorizePath);
    login.setQuery(query);
    return login.toString(QUrl::FullyEncoded);
}

// The browser may have added a slash: fjordtalk://nextcloud/?code=...
bool NextcloudAccount::isCallback(const QString &url) const
{
    const QUrl callback(url.trimmed());
    const QUrl expected(redirectUrl());
    return callback.scheme() == expected.scheme() && callback.host() == expected.host();
}

void NextcloudAccount::completeLogin(const QString &url)
{
    if (!isCallback(url) || m_busy)
        return;
    const QUrlQuery query(QUrl(url.trimmed()));
    const QString code = query.queryItemValue(QStringLiteral("code"), QUrl::FullyDecoded);
    const QString state = query.queryItemValue(QStringLiteral("state"), QUrl::FullyDecoded);
    if (m_state.isEmpty() || state != m_state) {
        setErrorText(tr("This is not the reply to the login you started. Please try again."));
        return;
    }
    m_state.clear();
    save();
    if (code.isEmpty()) {
        setErrorText(tr("Nextcloud did not allow the login. Please try again."));
        return;
    }
    requestTokens({{QStringLiteral("grant_type"), QStringLiteral("authorization_code")},
                   {QStringLiteral("code"), code},
                   {QStringLiteral("redirect_uri"), redirectUrl()}},
                  true);
}

void NextcloudAccount::logout()
{
    ++m_request;
    setBusy(false);
    setErrorText(QString());
    forgetTokens();
    answerWaiting(QString());
    emit loggedOut();
}

void NextcloudAccount::withAccessToken(std::function<void(const QString &)> then)
{
    if (!loggedIn()) {
        then(QString());
        return;
    }
    const QDateTime soon = QDateTime::currentDateTimeUtc().addSecs(ExpiryMarginSeconds);
    if (!m_accessToken.isEmpty() && m_expires.isValid() && m_expires > soon) {
        then(m_accessToken);
        return;
    }
    m_waiting.append(std::move(then));
    if (m_busy)
        return; // the running refresh answers
    requestTokens({{QStringLiteral("grant_type"), QStringLiteral("refresh_token")},
                   {QStringLiteral("refresh_token"), m_refreshToken}},
                  false);
}

void NextcloudAccount::expireAccessToken()
{
    m_expires = QDateTime();
}

void NextcloudAccount::requestTokens(NextcloudClient::Form form, bool isLogin)
{
    form.append({QStringLiteral("client_id"), m_clientId});
    form.append({QStringLiteral("client_secret"), m_clientSecret});
    setBusy(true);
    setErrorText(QString());
    const int request = ++m_request;
    m_client->postForm(m_server, TokenPath, form,
                       [this, request, isLogin](const NextcloudReply &reply) {
                           if (request == m_request)
                               onTokens(reply, isLogin);
                       });
}

void NextcloudAccount::onTokens(const NextcloudReply &reply, bool isLogin)
{
    setBusy(false);
    if (reply.ok() && takeTokens(reply.body)) {
        answerWaiting(m_accessToken);
        if (isLogin)
            emit loginFinished();
        return;
    }
    const bool refused = reply.status == 400 || reply.status == 401;
    if (isLogin && refused) {
        setErrorText(tr("Nextcloud refused the login. Check the client ID and the secret."));
    } else if (refused) {
        forgetTokens();
        setErrorText(tr("The login to Nextcloud is no longer valid. Please log in again."));
    } else {
        setErrorText(tr("Could not reach Nextcloud: %1")
                         .arg(reply.errorText.isEmpty() ? QString::number(reply.status)
                                                        : reply.errorText));
    }
    answerWaiting(QString());
}

bool NextcloudAccount::takeTokens(const QByteArray &json)
{
    const QJsonObject tokens = QJsonDocument::fromJson(json).object();
    const QString access = text(tokens, "access_token");
    const QString refresh = text(tokens, "refresh_token");
    if (access.isEmpty() || refresh.isEmpty())
        return false;
    const bool wasLoggedIn = loggedIn();
    m_accessToken = access;
    m_refreshToken = refresh;
    if (!text(tokens, "user_id").isEmpty())
        m_userId = text(tokens, "user_id");
    const int lifetime = tokens.value(QStringLiteral("expires_in")).toInt(DefaultLifetimeSeconds);
    m_expires = QDateTime::currentDateTimeUtc().addSecs(lifetime);
    save();
    emit accountChanged();
    if (!wasLoggedIn)
        emit loggedInChanged();
    return true;
}

void NextcloudAccount::forgetTokens()
{
    const bool wasLoggedIn = loggedIn();
    m_accessToken.clear();
    m_refreshToken.clear();
    m_userId.clear();
    m_state.clear();
    m_expires = QDateTime();
    save();
    emit accountChanged();
    if (wasLoggedIn)
        emit loggedInChanged();
}

void NextcloudAccount::answerWaiting(const QString &token)
{
    const QList<std::function<void(const QString &)>> waiting = m_waiting;
    m_waiting.clear();
    for (const std::function<void(const QString &)> &then : waiting)
        then(token);
}

void NextcloudAccount::load()
{
    QSettings settings(AccountStore::settingsPath(), QSettings::IniFormat);
    settings.beginGroup(Group);
    m_server = ServerUrl::normalize(text(settings, "server"));
    m_clientId = text(settings, "clientId");
    m_clientSecret = text(settings, "clientSecret");
    m_state = text(settings, "state");
    m_userId = text(settings, "userId");
    m_accessToken = text(settings, "accessToken");
    m_refreshToken = text(settings, "refreshToken");
    m_expires = settings.value(QStringLiteral("expires")).toDateTime();
}

void NextcloudAccount::save() const
{
    QSettings settings(AccountStore::settingsPath(), QSettings::IniFormat);
    settings.beginGroup(Group);
    settings.setValue(QStringLiteral("server"), m_server.toString(QUrl::FullyEncoded));
    settings.setValue(QStringLiteral("clientId"), m_clientId);
    settings.setValue(QStringLiteral("clientSecret"), m_clientSecret);
    settings.setValue(QStringLiteral("state"), m_state);
    settings.setValue(QStringLiteral("userId"), m_userId);
    settings.setValue(QStringLiteral("accessToken"), m_accessToken);
    settings.setValue(QStringLiteral("refreshToken"), m_refreshToken);
    settings.setValue(QStringLiteral("expires"), m_expires);
}

void NextcloudAccount::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void NextcloudAccount::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
