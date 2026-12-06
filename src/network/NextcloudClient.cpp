// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "NextcloudClient.h"
#include "core/ServerUrl.h"

#include <QBuffer>
#include <QCoreApplication>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>

namespace {

const int RequestTimeoutMs = 30000;

// QUrlQuery leaves "+" as it is, which a form reads as a space.
QByteArray encodeForm(const NextcloudClient::Form &form)
{
    QByteArray body;
    for (const QPair<QString, QString> &field : form) {
        if (!body.isEmpty())
            body += '&';
        body += QUrl::toPercentEncoding(field.first) + '=' + QUrl::toPercentEncoding(field.second);
    }
    return body;
}

} // namespace

NextcloudClient::NextcloudClient(QObject *parent)
    : QObject(parent)
    , m_network(new QNetworkAccessManager(this))
{
}

void NextcloudClient::postForm(const QUrl &server, const QString &path, const Form &form,
                               Handler handler)
{
    QNetworkRequest request = buildRequest(server, path, QString());
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("application/x-www-form-urlencoded"));
    request.setRawHeader("Accept", "application/json");
    track(m_network->post(request, encodeForm(form)), std::move(handler));
}

void NextcloudClient::propfind(const QUrl &server, const QString &path, const QString &token,
                               const QByteArray &xml, Handler handler)
{
    QNetworkRequest request = buildRequest(server, path, token);
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("application/xml; charset=utf-8"));
    request.setRawHeader("Depth", "0");
    auto *body = new QBuffer; // Qt 5.6 takes only a device here
    body->setData(xml);
    body->open(QIODevice::ReadOnly);
    QNetworkReply *reply = m_network->sendCustomRequest(request, "PROPFIND", body);
    body->setParent(reply);
    track(reply, std::move(handler));
}

void NextcloudClient::getOcs(const QUrl &server, const QString &path, const QString &token,
                             Handler handler)
{
    QNetworkRequest request = buildRequest(server, path, token);
    request.setRawHeader("Accept", "application/json");
    request.setRawHeader("OCS-APIRequest", "true");
    track(m_network->get(request), std::move(handler));
}

QNetworkRequest NextcloudClient::buildRequest(const QUrl &server, const QString &path,
                                              const QString &token) const
{
    QNetworkRequest request(ServerUrl::endpoint(server, path));
    request.setRawHeader("User-Agent", QStringLiteral("FjordTalk/%1 (Sailfish OS)")
                                           .arg(QCoreApplication::applicationVersion())
                                           .toUtf8());
    request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    if (!token.isEmpty())
        request.setRawHeader("Authorization", "Bearer " + token.toUtf8());
    return request;
}

void NextcloudClient::track(QNetworkReply *reply, Handler handler)
{
    QTimer::singleShot(RequestTimeoutMs, reply, &QNetworkReply::abort);
    connect(reply, &QNetworkReply::finished, this, [reply, handler]() {
        reply->deleteLater();
        NextcloudReply result;
        result.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        result.body = reply->readAll();
        if (reply->error() != QNetworkReply::NoError)
            result.errorText = reply->errorString();
        handler(result);
    });
}
