// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "NextcloudClient.h"
#include "core/ServerUrl.h"

#include <QBuffer>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>

namespace {

const int RequestTimeoutMs = 30000;
const QString FormType = QStringLiteral("application/x-www-form-urlencoded");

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

QJsonObject ocsPart(const QByteArray &body, const char *part)
{
    const QJsonObject ocs =
        QJsonDocument::fromJson(body).object().value(QStringLiteral("ocs")).toObject();
    return ocs.value(QLatin1String(part)).toObject();
}

} // namespace

QString NextcloudReply::problem() const
{
    return errorText.isEmpty() ? QString::number(status) : errorText;
}

QString NextcloudReply::ocsProblem() const
{
    const QString message = ocsPart(body, "meta").value(QStringLiteral("message")).toString();
    return message.isEmpty() ? problem() : message;
}

QJsonObject NextcloudReply::ocsData() const
{
    return ocsPart(body, "data");
}

NextcloudClient::NextcloudClient(QObject *parent)
    : QObject(parent)
    , m_network(new QNetworkAccessManager(this))
{
}

void NextcloudClient::postForm(const QUrl &server, const QString &path, const Form &form,
                               Handler handler)
{
    QNetworkRequest request = buildRequest(server, path, QByteArray());
    request.setHeader(QNetworkRequest::ContentTypeHeader, FormType);
    request.setRawHeader("Accept", "application/json");
    track(m_network->post(request, encodeForm(form)), std::move(handler));
}

void NextcloudClient::propfind(const QUrl &server, const QString &path,
                               const QByteArray &authorization, int depth,
                               const QByteArray &xml, Handler handler)
{
    sendXml("PROPFIND", buildRequest(server, path, authorization), depth, xml,
            std::move(handler));
}

void NextcloudClient::report(const QUrl &server, const QString &path,
                             const QByteArray &authorization, const QByteArray &xml,
                             Handler handler)
{
    sendXml("REPORT", buildRequest(server, path, authorization), 1, xml, std::move(handler));
}

// The Webcal header makes Nextcloud treat calendars subscribed to by link
// like its own, from the copy it keeps of them.
void NextcloudClient::sendXml(const QByteArray &verb, QNetworkRequest request, int depth,
                              const QByteArray &xml, Handler handler)
{
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("application/xml; charset=utf-8"));
    request.setRawHeader("Depth", QByteArray::number(depth));
    request.setRawHeader("X-NC-CalDAV-Webcal-Caching", "On");
    auto *body = new QBuffer; // Qt 5.6 takes only a device here
    body->setData(xml);
    body->open(QIODevice::ReadOnly);
    QNetworkReply *reply = m_network->sendCustomRequest(request, verb, body);
    body->setParent(reply);
    track(reply, std::move(handler));
}

void NextcloudClient::getOcs(const QUrl &server, const QString &path,
                             const QByteArray &authorization, Handler handler)
{
    track(m_network->get(buildOcsRequest(server, path, authorization)), std::move(handler));
}

void NextcloudClient::postOcs(const QUrl &server, const QString &path,
                              const QByteArray &authorization, const Form &form, Handler handler)
{
    QNetworkRequest request = buildOcsRequest(server, path, authorization);
    request.setHeader(QNetworkRequest::ContentTypeHeader, FormType);
    track(m_network->post(request, encodeForm(form)), std::move(handler));
}

void NextcloudClient::deleteOcs(const QUrl &server, const QString &path,
                                const QByteArray &authorization, Handler handler)
{
    track(m_network->deleteResource(buildOcsRequest(server, path, authorization)),
          std::move(handler));
}

QNetworkRequest NextcloudClient::buildOcsRequest(const QUrl &server, const QString &path,
                                                 const QByteArray &authorization) const
{
    QNetworkRequest request = buildRequest(server, path, authorization);
    request.setRawHeader("Accept", "application/json");
    request.setRawHeader("OCS-APIRequest", "true");
    return request;
}

QNetworkRequest NextcloudClient::buildRequest(const QUrl &server, const QString &path,
                                              const QByteArray &authorization) const
{
    QNetworkRequest request(ServerUrl::endpoint(server, path));
    request.setRawHeader("User-Agent", QStringLiteral("FjordTalk/%1 (Sailfish OS)")
                                           .arg(QCoreApplication::applicationVersion())
                                           .toUtf8());
    request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    if (!authorization.isEmpty())
        request.setRawHeader("Authorization", authorization);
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
