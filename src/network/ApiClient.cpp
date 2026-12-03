// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ApiClient.h"
#include "core/ServerUrl.h"

#include <QCoreApplication>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>

namespace {

const int RequestTimeoutMs = 30000;

QByteArray userAgent()
{
    return QStringLiteral("FjordTalk/%1 (Sailfish OS)")
        .arg(QCoreApplication::applicationVersion())
        .toUtf8();
}

ApiResponse toResponse(QNetworkReply *reply)
{
    ApiResponse response;
    response.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    response.json = QJsonDocument::fromJson(reply->readAll());
    response.token = reply->rawHeader("Token");
    if (reply->error() != QNetworkReply::NoError)
        response.error = ApiError::fromReply(response.status, response.json, reply->errorString());
    return response;
}

} // namespace

ApiClient::ApiClient(QObject *parent)
    : QObject(parent)
    , m_network(new QNetworkAccessManager(this))
{
}

QUrl ApiClient::server() const
{
    return m_server;
}

void ApiClient::setServer(const QUrl &server)
{
    m_server = server;
    emit credentialsChanged();
}

QString ApiClient::token() const
{
    return m_token;
}

void ApiClient::setToken(const QString &token)
{
    m_token = token;
    emit credentialsChanged();
}

void ApiClient::get(const QString &path, Handler handler)
{
    track(m_network->get(buildRequest(path)), std::move(handler));
}

void ApiClient::post(const QString &path, const QJsonObject &body, Handler handler)
{
    postJson(path, QJsonDocument(body), std::move(handler));
}

void ApiClient::post(const QString &path, const QJsonArray &body, Handler handler)
{
    postJson(path, QJsonDocument(body), std::move(handler));
}

void ApiClient::postJson(const QString &path, const QJsonDocument &body, Handler handler)
{
    const QByteArray payload = body.toJson(QJsonDocument::Compact);
    track(m_network->post(buildRequest(path), payload), std::move(handler));
}

QNetworkRequest ApiClient::buildRequest(const QString &path) const
{
    QNetworkRequest request(ServerUrl::endpoint(m_server, path));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Accept", "application/json");
    request.setRawHeader("X-Requested-With", "XMLHttpRequest");
    request.setRawHeader("User-Agent", userAgent());
    if (!m_token.isEmpty())
        request.setRawHeader("Authorization", "Bearer " + m_token.toUtf8());
    return request;
}

void ApiClient::track(QNetworkReply *reply, Handler handler)
{
    QTimer::singleShot(RequestTimeoutMs, reply, &QNetworkReply::abort);
    connect(reply, &QNetworkReply::finished, this, [reply, handler]() {
        reply->deleteLater();
        handler(toResponse(reply));
    });
}
