// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_URLHANDLER_H
#define FJORDTALK_URLHANDLER_H

#include <QObject>
#include <QStringList>

// Receives what the system hands to FjordTalk: the mmauth://callback address
// the web browser opens at the end of an SSO login, and a tapped notification
// (openMessage(), see SystemNotifications), also when the app was closed,
// and the Answer and Decline buttons of a ringing call's notification
// (answerCall(), declineCall(), showCall()).
//
// harbour-fjordtalk.desktop declares MimeType=x-scheme-handler/mmauth and
// X-Maemo-Service/-Object-Path/-Method, so Sailfish OS calls openUrl() over
// D-Bus (starting the app through Sailjail's ExecDBus when it is not running).
class UrlHandler : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.fsilye.fjordtalk")

public:
    explicit UrlHandler(QObject *parent = nullptr);

    // Claims the D-Bus name and object path (logs "dbus: ..."); false if
    // that failed. Gives the name up when the app quits.
    bool registerOnSessionBus();

public slots:
    Q_SCRIPTABLE void openUrl(const QStringList &urls);
    Q_SCRIPTABLE void openMessage(const QString &accountId, const QString &channelId,
                                  const QString &name, const QString &type,
                                  const QString &postId, const QString &postAt);
    Q_SCRIPTABLE void answerCall(const QString &channelId);
    Q_SCRIPTABLE void declineCall(const QString &channelId);
    Q_SCRIPTABLE void showCall(const QString &channelId);

signals:
    void urlReceived(const QString &url);
    void answerCallRequested(const QString &channelId);
    void declineCallRequested(const QString &channelId);
    void showCallRequested(const QString &channelId);
    void messageRequested(const QString &accountId, const QString &channelId, const QString &name,
                          const QString &type, const QString &postId, const QString &postAt);
};

#endif // FJORDTALK_URLHANDLER_H
