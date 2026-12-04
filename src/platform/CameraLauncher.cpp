// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "CameraLauncher.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDesktopServices>
#include <QFile>
#include <QStringList>
#include <QUrl>

namespace {

const QString ApplicationsDir = QStringLiteral("/usr/share/applications/");

} // namespace

CameraLauncher::CameraLauncher(QObject *parent)
    : QObject(parent)
    , m_camera(installedCamera())
{
}

CameraLauncher::Camera CameraLauncher::installedCamera()
{
    const QString proCam = ApplicationsDir + QStringLiteral("procam.desktop");
    if (QFile::exists(proCam))
        return {QStringLiteral("ProCam"), QStringLiteral("com.procam.camera"), proCam};
    return {QStringLiteral("Camera"), QStringLiteral("com.jolla.camera"),
            ApplicationsDir + QStringLiteral("jolla-camera.desktop")};
}

QString CameraLauncher::cameraName() const
{
    return m_camera.name;
}

void CameraLauncher::openCamera()
{
    QDBusMessage call = QDBusMessage::createMethodCall(
        m_camera.service, QStringLiteral("/"), m_camera.service + QStringLiteral(".ui"),
        QStringLiteral("showViewfinder"));
    call << QStringList();
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call),
                                                this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            &CameraLauncher::onViewfinderReply);
}

void CameraLauncher::onViewfinderReply(QDBusPendingCallWatcher *watcher)
{
    watcher->deleteLater();
    if (watcher->isError())
        openLauncher();
}

// The D-Bus call was refused (Sailjail) or failed: open the app's launcher.
void CameraLauncher::openLauncher()
{
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(m_camera.desktopFile)))
        emit failed(tr("Could not open %1.").arg(m_camera.name));
}
