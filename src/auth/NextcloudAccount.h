// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_NEXTCLOUDACCOUNT_H
#define FJORDTALK_NEXTCLOUDACCOUNT_H

#include <QDateTime>
#include <QObject>
#include <QTimer>
#include <QUrl>

class NextcloudClient;
struct NextcloudReply;

// The user's login to one Nextcloud server, made in the web browser the way
// Nextcloud's own apps do it (Login Flow v2). The user only gives the
// address: login() asks the server for a login page (browserRequested),
// where the user logs in as usual, single sign-on included. Meanwhile the
// server is asked every PollMs whether that is done; it then hands over a
// login name and a token made for FjordTalk. FjordTalk never sees the
// user's password.
//
// The token is kept in settings.conf until logout(), which also deletes it
// on the server. QML: "nextcloud".
class NextcloudAccount : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool loggedIn READ loggedIn NOTIFY accountChanged)
    // A login is under way, in the browser or with the server.
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(QString server READ serverText NOTIFY accountChanged)
    Q_PROPERTY(QString userId READ userId NOTIFY accountChanged)

public:
    static constexpr int PollMs = 2000;
    static constexpr int LoginMinutes = 20; // as long as Nextcloud waits

    explicit NextcloudAccount(NextcloudClient *client, QObject *parent = nullptr);

    bool loggedIn() const;
    bool busy() const;
    QString errorText() const;
    QUrl server() const;
    QString serverText() const;
    QString userId() const;
    // The Authorization header for requests to the server.
    QByteArray authorization() const;
    // CalDAV: the folder with the user's calendars, and the user.
    QString calendarHomePath() const;
    QString principalPath() const;
    // WebDAV: the user's files, without a "/" at the end.
    QString filesPath() const;

    Q_INVOKABLE void login(const QString &server);
    Q_INVOKABLE void cancelLogin();
    Q_INVOKABLE void logout();
    // The server no longer accepts the token.
    void reject();

signals:
    void busyChanged();
    void errorTextChanged();
    void accountChanged();
    void browserRequested(const QString &url);
    void loginFinished();
    void loggedOut();

private:
    void load();
    void save() const;
    void onLoginPage(const NextcloudReply &reply);
    void poll();
    void onPoll(const NextcloudReply &reply);
    void fetchUser();
    void onUser(const NextcloudReply &reply);
    void fail(const QString &message);
    void deleteToken();
    void forgetToken();
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    NextcloudClient *m_client;
    QUrl m_server;
    QString m_loginName; // may differ from the user id
    QString m_token;
    QString m_userId;
    QString m_pollToken;
    QDateTime m_pollUntil;
    QTimer m_pollTimer;
    QString m_errorText;
    int m_request = 0; // replies to an earlier login are ignored
    bool m_busy = false;
};

#endif // FJORDTALK_NEXTCLOUDACCOUNT_H
