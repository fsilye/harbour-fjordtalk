// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "NextcloudAccount.h"
#include "AccountStore.h"
#include "core/ServerUrl.h"
#include "network/NextcloudClient.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>

namespace {

const QString LoginPath = QStringLiteral("/index.php/login/v2");
const QString PollPath = QStringLiteral("/index.php/login/v2/poll");
const QString UserPath = QStringLiteral("/ocs/v2.php/cloud/user?format=json");
const QString TokenPath = QStringLiteral("/ocs/v2.php/core/apppassword?format=json");
const QString Group = QStringLiteral("nextcloud");

QString text(const QSettings &settings, const char *key)
{
    return settings.value(QLatin1String(key)).toString();
}

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

QString encoded(const QString &userId)
{
    return QString::fromLatin1(QUrl::toPercentEncoding(userId));
}

} // namespace

NextcloudAccount::NextcloudAccount(NextcloudClient *client, QObject *parent)
    : QObject(parent)
    , m_client(client)
{
    m_pollTimer.setInterval(PollMs);
    m_pollTimer.setSingleShot(true);
    connect(&m_pollTimer, &QTimer::timeout, this, &NextcloudAccount::poll);
    load();
}

bool NextcloudAccount::loggedIn() const
{
    return !m_token.isEmpty() && !m_userId.isEmpty();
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

QByteArray NextcloudAccount::authorization() const
{
    return "Basic " + (m_loginName + QLatin1Char(':') + m_token).toUtf8().toBase64();
}

QString NextcloudAccount::calendarHomePath() const
{
    return QStringLiteral("/remote.php/dav/calendars/%1/").arg(encoded(m_userId));
}

QString NextcloudAccount::principalPath() const
{
    return QStringLiteral("/remote.php/dav/principals/users/%1/").arg(encoded(m_userId));
}

QString NextcloudAccount::filesPath() const
{
    return QStringLiteral("/remote.php/dav/files/") + encoded(m_userId);
}

void NextcloudAccount::login(const QString &server)
{
    cancelLogin();
    const QUrl url = ServerUrl::normalize(server);
    if (!url.isValid() || url.scheme() != QLatin1String("https")) {
        setErrorText(tr("Please enter a valid address that starts with https://."));
        return;
    }
    setErrorText(QString());
    m_server = url;
    save();
    emit accountChanged();
    setBusy(true);
    const int request = m_request;
    m_client->postForm(m_server, LoginPath, {}, [this, request](const NextcloudReply &reply) {
        if (request == m_request)
            onLoginPage(reply);
    });
}

void NextcloudAccount::cancelLogin()
{
    ++m_request;
    m_pollTimer.stop();
    m_pollToken.clear();
    if (!loggedIn()) { // a token may just have arrived
        deleteToken();
        m_token.clear();
    }
    setBusy(false);
}

void NextcloudAccount::logout()
{
    cancelLogin();
    setErrorText(QString());
    deleteToken();
    forgetToken();
    emit loggedOut();
}

void NextcloudAccount::reject()
{
    forgetToken();
    setErrorText(tr("The login to Nextcloud is no longer valid. Please log in again."));
}

void NextcloudAccount::onLoginPage(const NextcloudReply &reply)
{
    const QJsonObject flow = QJsonDocument::fromJson(reply.body).object();
    const QUrl page(text(flow, "login"));
    m_pollToken = text(flow.value(QStringLiteral("poll")).toObject(), "token");
    if (!reply.ok()) {
        fail(tr("Could not reach Nextcloud: %1").arg(reply.problem()));
    } else if (m_pollToken.isEmpty() || page.scheme() != QLatin1String("https")) {
        fail(tr("This server did not offer a Nextcloud login. Check the address."));
    } else {
        m_pollUntil = QDateTime::currentDateTimeUtc().addSecs(LoginMinutes * 60);
        m_pollTimer.start();
        emit browserRequested(page.toString(QUrl::FullyEncoded));
    }
}

void NextcloudAccount::poll()
{
    if (QDateTime::currentDateTimeUtc() > m_pollUntil) {
        fail(tr("The login was not completed in time. Please try again."));
        return;
    }
    const int request = m_request;
    m_client->postForm(m_server, PollPath, {{QStringLiteral("token"), m_pollToken}},
                       [this, request](const NextcloudReply &reply) {
                           if (request == m_request)
                               onPoll(reply);
                       });
}

// 404 until the user is done; a lost connection is simply tried again. The
// server gives the token only once.
void NextcloudAccount::onPoll(const NextcloudReply &reply)
{
    if (!reply.ok()) {
        m_pollTimer.start();
        return;
    }
    const QJsonObject login = QJsonDocument::fromJson(reply.body).object();
    m_loginName = text(login, "loginName");
    m_token = text(login, "appPassword");
    m_pollToken.clear();
    if (m_loginName.isEmpty() || m_token.isEmpty())
        fail(tr("Nextcloud did not allow the login. Please try again."));
    else
        fetchUser();
}

void NextcloudAccount::fetchUser()
{
    const int request = m_request;
    m_client->getOcs(m_server, UserPath, authorization(),
                     [this, request](const NextcloudReply &reply) {
                         if (request == m_request)
                             onUser(reply);
                     });
}

void NextcloudAccount::onUser(const NextcloudReply &reply)
{
    const QString userId = text(reply.ocsData(), "id");
    if (!reply.ok() || userId.isEmpty()) {
        deleteToken();
        forgetToken();
        fail(tr("Could not reach Nextcloud: %1").arg(reply.problem()));
        return;
    }
    m_userId = userId;
    save();
    setBusy(false);
    emit accountChanged();
    emit loginFinished();
}

void NextcloudAccount::fail(const QString &message)
{
    cancelLogin();
    setErrorText(message);
}

// Best effort: the user can also delete it in Nextcloud (Personal settings
// → Security → Devices & sessions).
void NextcloudAccount::deleteToken()
{
    if (!m_token.isEmpty())
        m_client->deleteOcs(m_server, TokenPath, authorization(), [](const NextcloudReply &) {});
}

void NextcloudAccount::forgetToken()
{
    m_loginName.clear();
    m_token.clear();
    m_userId.clear();
    save();
    emit accountChanged();
}

void NextcloudAccount::load()
{
    QSettings settings(AccountStore::settingsPath(), QSettings::IniFormat);
    settings.beginGroup(Group);
    m_server = ServerUrl::normalize(text(settings, "server"));
    m_loginName = text(settings, "loginName");
    m_token = text(settings, "token");
    m_userId = text(settings, "userId");
    // 0.11 logged in with OAuth2: that login and its client are not used.
    if (settings.contains(QStringLiteral("clientId"))) {
        settings.remove(QString());
        settings.setValue(QStringLiteral("server"), serverText());
        m_userId.clear();
    }
}

void NextcloudAccount::save() const
{
    QSettings settings(AccountStore::settingsPath(), QSettings::IniFormat);
    settings.beginGroup(Group);
    settings.setValue(QStringLiteral("server"), serverText());
    settings.setValue(QStringLiteral("loginName"), m_loginName);
    settings.setValue(QStringLiteral("token"), m_token);
    settings.setValue(QStringLiteral("userId"), m_userId);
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
