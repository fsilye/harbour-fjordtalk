// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ApiClient.h"
#include "core/ServerUrl.h"

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QHttpMultiPart>
#include <QMimeDatabase>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUuid>

namespace {

const int RequestTimeoutMs = 30000;
const int ActionTimeoutMs = 5 * 60 * 1000;
const int UploadTimeoutMs = 10 * 60 * 1000;
const QString FilesPath = QStringLiteral("/api/v4/files");

QHttpPart textPart(const QString &name, const QString &value)
{
    QHttpPart part;
    part.setHeader(QNetworkRequest::ContentDispositionHeader,
                   QStringLiteral("form-data; name=\"%1\"").arg(name));
    part.setBody(value.toUtf8());
    return part;
}

// For between quotes in a header.
QString quotable(QString text)
{
    return text.replace(QLatin1Char('\\'), QStringLiteral("\\\\"))
        .replace(QLatin1Char('"'), QStringLiteral("\\\""))
        .replace(QLatin1Char('\n'), QLatin1Char(' '))
        .replace(QLatin1Char('\r'), QLatin1Char(' '));
}

QHttpPart filePart(QFile *file)
{
    const QFileInfo info(*file);
    QHttpPart part;
    part.setHeader(QNetworkRequest::ContentDispositionHeader,
                   QStringLiteral("form-data; name=\"files\"; filename=\"%1\"")
                       .arg(quotable(info.fileName())));
    part.setHeader(QNetworkRequest::ContentTypeHeader,
                   QMimeDatabase().mimeTypeForFile(info).name());
    part.setBodyDevice(file);
    return part;
}

// Qt's own boundary contains base64 characters such as '/' and '=', which
// must be quoted in the Content-Type header; Mattermost (Go) rejects it
// unquoted ("Error reading or parsing request data"). Letters and digits
// need no quoting anywhere.
QByteArray safeBoundary()
{
    return QByteArray("FjordTalkBoundary") + QUuid::createUuid().toRfc4122().toHex();
}

ApiResponse failure(const QString &message)
{
    ApiResponse response;
    response.error.failed = true;
    response.error.message = message;
    return response;
}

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
    track(m_network->get(buildRequest(path)), std::move(handler), RequestTimeoutMs);
}

void ApiClient::post(const QString &path, const QJsonObject &body, Handler handler)
{
    postJson(path, QJsonDocument(body), std::move(handler));
}

void ApiClient::postEmpty(const QString &path, Handler handler)
{
    track(m_network->post(buildRequest(path), QByteArray()), std::move(handler), ActionTimeoutMs);
}

void ApiClient::put(const QString &path, const QJsonObject &body, Handler handler)
{
    putJson(path, QJsonDocument(body), std::move(handler));
}

void ApiClient::put(const QString &path, const QJsonArray &body, Handler handler)
{
    putJson(path, QJsonDocument(body), std::move(handler));
}

void ApiClient::putJson(const QString &path, const QJsonDocument &body, Handler handler)
{
    const QByteArray payload = body.toJson(QJsonDocument::Compact);
    track(m_network->put(buildRequest(path), payload), std::move(handler), RequestTimeoutMs);
}

void ApiClient::deleteResource(const QString &path, Handler handler)
{
    track(m_network->deleteResource(buildRequest(path)), std::move(handler), RequestTimeoutMs);
}

void ApiClient::post(const QString &path, const QJsonArray &body, Handler handler)
{
    postJson(path, QJsonDocument(body), std::move(handler));
}

void ApiClient::postJson(const QString &path, const QJsonDocument &body, Handler handler)
{
    const QByteArray payload = body.toJson(QJsonDocument::Compact);
    track(m_network->post(buildRequest(path), payload), std::move(handler), RequestTimeoutMs);
}

void ApiClient::uploadFile(const QString &channelId, const QString &filePath, Handler handler)
{
    auto *file = new QFile(filePath);
    if (!file->open(QIODevice::ReadOnly)) {
        delete file;
        handler(failure(tr("Cannot read %1").arg(QFileInfo(filePath).fileName())));
        return;
    }
    auto *form = new QHttpMultiPart(QHttpMultiPart::FormDataType);
    form->setBoundary(safeBoundary());
    form->append(textPart(QStringLiteral("channel_id"), channelId));
    form->append(filePart(file));
    file->setParent(form);
    QNetworkRequest request = buildRequest(FilesPath);
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QByteArray("multipart/form-data; boundary=") + form->boundary());
    QNetworkReply *reply = m_network->post(request, form);
    form->setParent(reply);
    track(reply, std::move(handler), UploadTimeoutMs);
}

QNetworkReply *ApiClient::download(const QString &fileId)
{
    QNetworkRequest request = buildRequest(FilesPath + QLatin1Char('/') + fileId);
    request.setRawHeader("Accept", "*/*");
    return m_network->get(request);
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

void ApiClient::track(QNetworkReply *reply, Handler handler, int timeoutMs)
{
    QTimer::singleShot(timeoutMs, reply, &QNetworkReply::abort);
    connect(reply, &QNetworkReply::finished, this, [reply, handler]() {
        reply->deleteLater();
        handler(toResponse(reply));
    });
}
