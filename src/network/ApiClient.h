// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_APICLIENT_H
#define FJORDTALK_APICLIENT_H

#include "core/ApiError.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QUrl>

#include <functional>

class QNetworkAccessManager;
class QNetworkReply;
class QNetworkRequest;

struct ApiResponse
{
    int status = 0;
    QJsonDocument json;
    QByteArray token; // "Token" response header, sent by /users/login
    ApiError error;

    bool ok() const { return !error.failed; }
};

// Thin asynchronous client for the Mattermost REST API (v4). It knows the
// server and the session token, and hands each parsed response to a callback.
class ApiClient : public QObject
{
    Q_OBJECT

public:
    using Handler = std::function<void(const ApiResponse &)>;

    explicit ApiClient(QObject *parent = nullptr);

    QUrl server() const;
    void setServer(const QUrl &server);
    QString token() const;
    void setToken(const QString &token);

    // Paths start at the server root, e.g. "/api/v4/users/me".
    void get(const QString &path, Handler handler);
    void post(const QString &path, const QJsonObject &body, Handler handler);
    void post(const QString &path, const QJsonArray &body, Handler handler);
    // Without a body, for actions that take none. The server may reply only
    // when the action is done, so there is more time for it.
    void postEmpty(const QString &path, Handler handler);
    void put(const QString &path, const QJsonObject &body, Handler handler);
    void put(const QString &path, const QJsonArray &body, Handler handler);
    void deleteResource(const QString &path, Handler handler);
    // Uploads one file to a channel (POST /api/v4/files, multipart). The
    // reply's file_infos[0].id is used to attach it to a post.
    void uploadFile(const QString &channelId, const QString &filePath, Handler handler);
    // The content of a file (GET /api/v4/files/{id}), to read while it comes
    // (see FileDownload). The caller owns the reply and its timeout.
    QNetworkReply *download(const QString &fileId);

signals:
    // The server or the token changed (see AuthorizedNetworkFactory).
    void credentialsChanged();

private:
    void postJson(const QString &path, const QJsonDocument &body, Handler handler);
    void putJson(const QString &path, const QJsonDocument &body, Handler handler);
    QNetworkRequest buildRequest(const QString &path) const;
    void track(QNetworkReply *reply, Handler handler, int timeoutMs);

    QNetworkAccessManager *m_network;
    QUrl m_server;
    QString m_token;
};

#endif // FJORDTALK_APICLIENT_H
