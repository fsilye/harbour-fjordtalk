// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CAMERALAUNCHER_H
#define FJORDTALK_CAMERALAUNCHER_H

#include <QDateTime>
#include <QFileSystemWatcher>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

class QDBusPendingCallWatcher;

// Opens a camera app to take a photo or video: ProCam when it is installed
// (/usr/share/applications/procam.desktop), else the Sailfish OS camera.
// Both are asked over D-Bus to show their viewfinder
// (<service>.ui.showViewfinder, as their own launchers do). Sailjail may
// refuse that call from a sandboxed app; then the camera's launcher is
// opened through the system's file opener instead. QML: "cameraLauncher".
//
// Neither camera hands its photos back, so after opening it the launcher
// watches the camera folders (Pictures|Videos/ProCam, Pictures|Videos/
// Camera). Once FjordTalk is in front again, the photos and videos saved
// since the camera was opened - each unchanged for a moment, so it is
// fully written - are reported with capturesFound(). It waits at most
// WaitMinutes.
class CameraLauncher : public QObject
{
    Q_OBJECT
    // "ProCam" or "Camera", for the menu text.
    Q_PROPERTY(QString cameraName READ cameraName CONSTANT)

public:
    explicit CameraLauncher(QObject *parent = nullptr);

    QString cameraName() const;

    static constexpr int WaitMinutes = 15;

    Q_INVOKABLE void openCamera();
    Q_INVOKABLE void stopWaiting();

signals:
    void failed(const QString &message);
    // Local paths, oldest first.
    void capturesFound(const QStringList &files);

private:
    struct Camera
    {
        QString name;
        QString service;     // e.g. "com.procam.camera"
        QString desktopFile; // its launcher
    };

    static Camera installedCamera();
    void onViewfinderReply(QDBusPendingCallWatcher *watcher);
    void openLauncher();
    void startWaiting();
    void checkCaptures();
    QStringList newCaptures(bool *stillWriting) const;

    Camera m_camera;
    QFileSystemWatcher m_watcher;
    QTimer m_settle;    // after a folder change or returning to FjordTalk
    QDateTime m_since;  // when the camera was opened
    bool m_waiting = false;
};

#endif // FJORDTALK_CAMERALAUNCHER_H
