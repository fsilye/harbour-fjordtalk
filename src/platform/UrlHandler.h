// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_URLHANDLER_H
#define FJORDTALK_URLHANDLER_H

#include <QObject>
#include <QStringList>

// Receives URLs that the system hands to FjordTalk - the mmauth://callback
// address the web browser opens at the end of an SSO login, and
// fjordtalk://nextcloud at the end of a Nextcloud login (NextcloudAccount).
//
// harbour-fjordtalk.desktop declares x-scheme-handler/mmauth and /fjordtalk, and
// X-Maemo-Service/-Object-Path/-Method, so Sailfish OS calls openUrl() over
// D-Bus (starting the app through Sailjail's ExecDBus when it is not running).
class UrlHandler : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.fsilye.fjordtalk")

public:
    explicit UrlHandler(QObject *parent = nullptr);

    // Claims the D-Bus name and object path; false if that failed.
    bool registerOnSessionBus();

public slots:
    Q_SCRIPTABLE void openUrl(const QStringList &urls);

signals:
    void urlReceived(const QString &url);
};

#endif // FJORDTALK_URLHANDLER_H
