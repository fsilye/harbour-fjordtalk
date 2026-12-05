// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_AUTHORIZEDNETWORKFACTORY_H
#define FJORDTALK_AUTHORIZEDNETWORKFACTORY_H

#include <QMutex>
#include <QQmlNetworkAccessManagerFactory>
#include <QString>
#include <QUrl>

// Network access for QML (Image elements and the like): requests to the
// Mattermost server carry the session token, so QML can show pictures that
// need a login, such as profile pictures (/api/v4/users/{id}/image).
// Requests to any other host are sent without it. QML may create network
// managers on other threads, so the credentials are guarded by a mutex.
//
// Responses are kept in a disk cache in the app's cache folder
// (~/.cache/io.github.fsilye/harbour-fjordtalk/), so pictures - emoji
// above all, which are always taken from the cache when there - are not
// downloaded again on every start.
class AuthorizedNetworkFactory : public QQmlNetworkAccessManagerFactory
{
public:
    QNetworkAccessManager *create(QObject *parent) override;

    void setCredentials(const QUrl &server, const QString &token);
    // The Authorization header value for a request, empty when the URL is
    // not on the server or there is no session.
    QByteArray authorizationFor(const QUrl &url) const;

private:
    mutable QMutex m_mutex;
    QString m_serverPrefix; // "https://host[:port][/path]/"
    QString m_token;
};

#endif // FJORDTALK_AUTHORIZEDNETWORKFACTORY_H
