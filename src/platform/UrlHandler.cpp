// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "UrlHandler.h"

#include <QDBusConnection>

namespace {

// Sailjail lets the app own <OrganizationName>.<ApplicationName>.
const QString ServiceName = QStringLiteral("io.github.fsilye.harbour-fjordtalk");
const QString ObjectPath = QStringLiteral("/");

} // namespace

UrlHandler::UrlHandler(QObject *parent)
    : QObject(parent)
{
}

bool UrlHandler::registerOnSessionBus()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    return bus.registerObject(ObjectPath, this, QDBusConnection::ExportScriptableSlots)
           && bus.registerService(ServiceName);
}

void UrlHandler::openUrl(const QStringList &urls)
{
    for (const QString &url : urls)
        emit urlReceived(url);
}

void UrlHandler::openMessage(const QString &accountId, const QString &channelId,
                             const QString &name, const QString &type, const QString &postId,
                             const QString &postAt)
{
    emit messageRequested(accountId, channelId, name, type, postId, postAt);
}

void UrlHandler::answerCall(const QString &channelId)
{
    emit answerCallRequested(channelId);
}

void UrlHandler::declineCall(const QString &channelId)
{
    emit declineCallRequested(channelId);
}

void UrlHandler::showCall(const QString &channelId)
{
    emit showCallRequested(channelId);
}
