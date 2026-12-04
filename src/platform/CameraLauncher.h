// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CAMERALAUNCHER_H
#define FJORDTALK_CAMERALAUNCHER_H

#include <QObject>
#include <QString>

class QDBusPendingCallWatcher;

// Opens a camera app to take a photo or video: ProCam when it is installed
// (/usr/share/applications/procam.desktop), else the Sailfish OS camera.
// Both are asked over D-Bus to show their viewfinder
// (<service>.ui.showViewfinder, as their own launchers do). Sailjail may
// refuse that call from a sandboxed app; then the camera's launcher is
// opened through the system's file opener instead. QML: "cameraLauncher".
class CameraLauncher : public QObject
{
    Q_OBJECT
    // "ProCam" or "Camera", for the menu text.
    Q_PROPERTY(QString cameraName READ cameraName CONSTANT)

public:
    explicit CameraLauncher(QObject *parent = nullptr);

    QString cameraName() const;

    Q_INVOKABLE void openCamera();

signals:
    void failed(const QString &message);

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

    Camera m_camera;
};

#endif // FJORDTALK_CAMERALAUNCHER_H
