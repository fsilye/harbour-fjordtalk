// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "UrlHandler.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>

namespace {

// Sailjail lets the app own <OrganizationName>.<ApplicationName>.
const QString ServiceName = QStringLiteral("io.github.fsilye.harbour-fjordtalk");
const QString ObjectPath = QStringLiteral("/");

} // namespace

UrlHandler::UrlHandler(QObject *parent)
    : QObject(parent)
{
}

// The name is claimed so that a later FjordTalk may take it over
// (AllowReplacement), and this one takes it from an earlier one that lets it
// (ReplaceExistingService). It is given up as soon as the app quits: on the
// phone a FjordTalk that hung while closing kept the name without its object
// ("No such object path '/'"), and every SSO answer and notification tap
// went to it.
bool UrlHandler::registerOnSessionBus()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    const bool object = bus.registerObject(ObjectPath, this,
                                           QDBusConnection::ExportScriptableSlots);
    bool name = false;
    if (QDBusConnectionInterface *busInterface = bus.interface()) {
        const QDBusReply<QDBusConnectionInterface::RegisterServiceReply> reply =
            busInterface->registerService(ServiceName,
                                          QDBusConnectionInterface::ReplaceExistingService,
                                          QDBusConnectionInterface::AllowReplacement);
        name = reply.isValid() && reply.value() == QDBusConnectionInterface::ServiceRegistered;
    }
    qWarning("dbus: object %s, name %s", object ? "registered" : "NOT registered",
             name ? "ours" : "NOT ours (another FjordTalk has it?)");
    connect(qApp, &QCoreApplication::aboutToQuit, this, [] {
        QDBusConnection quitting = QDBusConnection::sessionBus();
        quitting.unregisterService(ServiceName);
        quitting.unregisterObject(ObjectPath);
    });
    return object && name;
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
