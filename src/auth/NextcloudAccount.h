// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_NEXTCLOUDACCOUNT_H
#define FJORDTALK_NEXTCLOUDACCOUNT_H

#include "network/NextcloudClient.h"

#include <QDateTime>
#include <QObject>
#include <QUrl>

#include <functional>

// The user's login to one Nextcloud server, with OAuth2 in the web browser
// (authorization code). Nextcloud knows only clients that its administrator
// added (Administration settings → Security → OAuth 2.0 clients), so the
// user enters that client's ID and secret. The browser returns to
// redirectUrl (fjordtalk://nextcloud, see UrlHandler) with a code, which is
// exchanged for an access token (one hour) and a refresh token. Each
// refresh replaces both, so they are saved at once.
//
// Everything is kept in settings.conf; logging out forgets the tokens but
// keeps the server and the client for the next login. QML: "nextcloud".
class NextcloudAccount : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool loggedIn READ loggedIn NOTIFY loggedInChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(QString server READ serverText NOTIFY accountChanged)
    Q_PROPERTY(QString userId READ userId NOTIFY accountChanged)
    Q_PROPERTY(QString clientId READ clientId NOTIFY accountChanged)
    Q_PROPERTY(QString clientSecret READ clientSecret NOTIFY accountChanged)
    Q_PROPERTY(QString redirectUrl READ redirectUrl CONSTANT)

public:
    explicit NextcloudAccount(NextcloudClient *client, QObject *parent = nullptr);

    bool loggedIn() const;
    bool busy() const;
    QString errorText() const;
    QUrl server() const;
    QString serverText() const;
    QString userId() const;
    QString clientId() const;
    QString clientSecret() const;
    QString redirectUrl() const;

    // The address to open in the web browser, or "" (errorText says why).
    Q_INVOKABLE QString loginUrl(const QString &server, const QString &clientId,
                                 const QString &clientSecret);
    Q_INVOKABLE bool isCallback(const QString &url) const;
    Q_INVOKABLE void logout();

    // Calls then with a valid access token, refreshed first when needed;
    // with "" when there is none (not logged in, no connection).
    void withAccessToken(std::function<void(const QString &)> then);
    // The server refused the access token: refresh it the next time.
    void expireAccessToken();

public slots:
    // Finishes the login from the address the browser returned to.
    void completeLogin(const QString &url);

signals:
    void loggedInChanged();
    void busyChanged();
    void errorTextChanged();
    void accountChanged();
    void loginFinished();
    void loggedOut();

private:
    void load();
    void save() const;
    void requestTokens(NextcloudClient::Form form, bool isLogin);
    void onTokens(const NextcloudReply &reply, bool isLogin);
    bool takeTokens(const QByteArray &json);
    void forgetTokens();
    void answerWaiting(const QString &token);
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    NextcloudClient *m_client;
    QUrl m_server;
    QString m_clientId;
    QString m_clientSecret;
    QString m_state; // of the login under way in the browser
    QString m_userId;
    QString m_accessToken;
    QString m_refreshToken;
    QDateTime m_expires;
    QString m_errorText;
    QList<std::function<void(const QString &)>> m_waiting;
    int m_request = 0; // replies to an earlier login are ignored
    bool m_busy = false;
};

#endif // FJORDTALK_NEXTCLOUDACCOUNT_H
