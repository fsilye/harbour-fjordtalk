// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_RINGER_H
#define FJORDTALK_RINGER_H

#include <QObject>

class QDBusPendingCallWatcher;

// The ringtone of an incoming call (0.50): Sailfish OS's feedback daemon
// (ngfd, com.nokia.NonGraphicFeedback1 on the system bus, which Sailjail's
// Base permission allows) plays its "voip_ringtone" event, with the user's
// ringtone, volume and vibration, until stop(). QML type FjordTalk 1.0
// Ringer.
class Ringer : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool ringing READ ringing NOTIFY ringingChanged)

public:
    explicit Ringer(QObject *parent = nullptr);
    ~Ringer() override;

    bool ringing() const;

    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();

signals:
    void ringingChanged();

private:
    void onPlayed(QDBusPendingCallWatcher *watcher);
    void stopEvent(quint32 id);

    bool m_wanted = false;
    bool m_waiting = false; // for Play's answer
    quint32 m_eventId = 0;
};

#endif // FJORDTALK_RINGER_H
