// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "CameraLauncher.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QStandardPaths>
#include <QUrl>

#include <algorithm>

namespace {

const QString ApplicationsDir = QStringLiteral("/usr/share/applications/");
const int SettleMs = 1500;

QStringList cameraFolders()
{
    const QString pictures = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    const QString videos = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    QStringList folders;
    for (const QString &name : {QStringLiteral("/ProCam"), QStringLiteral("/Camera")})
        folders << pictures + name << videos + name;
    return folders;
}

QStringList mediaPatterns()
{
    return {QStringLiteral("*.jpg"), QStringLiteral("*.jpeg"), QStringLiteral("*.png"),
            QStringLiteral("*.heic"), QStringLiteral("*.heif"), QStringLiteral("*.mp4"),
            QStringLiteral("*.mov"), QStringLiteral("*.mkv"), QStringLiteral("*.webm")};
}

bool appInFront()
{
    return QGuiApplication::applicationState() == Qt::ApplicationActive;
}

} // namespace

CameraLauncher::CameraLauncher(QObject *parent)
    : QObject(parent)
    , m_camera(installedCamera())
{
    m_settle.setSingleShot(true);
    m_settle.setInterval(SettleMs);
    connect(&m_settle, &QTimer::timeout, this, &CameraLauncher::checkCaptures);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_settle,
            static_cast<void (QTimer::*)()>(&QTimer::start));
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, &m_settle,
            static_cast<void (QTimer::*)()>(&QTimer::start));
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
    startWaiting();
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

void CameraLauncher::startWaiting()
{
    stopWaiting();
    m_since = QDateTime::currentDateTime();
    m_waiting = true;
    for (const QString &folder : cameraFolders()) {
        if (QDir(folder).exists())
            m_watcher.addPath(folder);
    }
}

void CameraLauncher::stopWaiting()
{
    m_waiting = false;
    m_settle.stop();
    if (!m_watcher.directories().isEmpty())
        m_watcher.removePaths(m_watcher.directories());
}

void CameraLauncher::checkCaptures()
{
    if (!m_waiting || !appInFront())
        return;
    if (m_since.secsTo(QDateTime::currentDateTime()) > WaitMinutes * 60) {
        stopWaiting();
        return;
    }
    bool stillWriting = false;
    const QStringList files = newCaptures(&stillWriting);
    if (stillWriting) {
        m_settle.start();
        return;
    }
    if (files.isEmpty())
        return; // keep waiting: ProCam may still be processing
    stopWaiting();
    emit capturesFound(files);
}

// Photos and videos saved since the camera was opened, oldest first. A
// file changed within the last SettleMs may still be being written.
QStringList CameraLauncher::newCaptures(bool *stillWriting) const
{
    const QDateTime settled = QDateTime::currentDateTime().addMSecs(-SettleMs);
    QFileInfoList found;
    for (const QString &folder : cameraFolders()) {
        for (const QFileInfo &file : QDir(folder).entryInfoList(mediaPatterns(), QDir::Files)) {
            if (file.lastModified() < m_since)
                continue;
            *stillWriting = *stillWriting || file.lastModified() > settled;
            found.append(file);
        }
    }
    std::sort(found.begin(), found.end(), [](const QFileInfo &a, const QFileInfo &b) {
        return a.lastModified() < b.lastModified();
    });
    QStringList files;
    for (const QFileInfo &file : found)
        files.append(file.absoluteFilePath());
    return files;
}
