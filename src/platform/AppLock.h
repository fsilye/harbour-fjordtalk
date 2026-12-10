// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_APPLOCK_H
#define FJORDTALK_APPLOCK_H

#include <QByteArray>
#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QTimer>

// The app lock: a PIN code of 4 to 8 digits asked for when FjordTalk starts
// and when it comes back after being away for timeout seconds (0: at once).
// Only a salted PBKDF2-HMAC-SHA256 hash of the PIN is kept, in
// settings.conf (AccountStore::settingsPath). After 5 wrong PINs in a row
// the next try must wait, 30 seconds and twice as long after each further
// wrong one; this is kept too, so a restart does not help. QML: "appLock".
class AppLock : public QObject
{
    Q_OBJECT
    // A PIN is set.
    Q_PROPERTY(bool enabled READ enabled NOTIFY enabledChanged)
    Q_PROPERTY(bool locked READ locked NOTIFY lockedChanged)
    // Seconds away from the app before it locks; 0: as soon as it is left.
    Q_PROPERTY(int timeout READ timeout WRITE setTimeout NOTIFY timeoutChanged)
    // Seconds until the next PIN may be tried; 0: now.
    Q_PROPERTY(int waitSeconds READ waitSeconds NOTIFY waitChanged)

public:
    explicit AppLock(QObject *parent = nullptr);

    bool enabled() const;
    bool locked() const;
    int timeout() const;
    void setTimeout(int seconds);
    int waitSeconds() const;

    Q_INVOKABLE static bool isValidPin(const QString &pin);
    // Whether pin is the PIN; a wrong one counts as a failed try. Always
    // false while waitSeconds > 0.
    Q_INVOKABLE bool check(const QString &pin);
    // check, then unlocks when right.
    Q_INVOKABLE bool unlock(const QString &pin);
    // Turns the lock on with pin; only while it is off.
    Q_INVOKABLE bool turnOn(const QString &pin);
    Q_INVOKABLE bool turnOff(const QString &pin);
    Q_INVOKABLE bool changePin(const QString &current, const QString &pin);
    // The PIN is forgotten: off and unlocked; pinForgotten tells the app to
    // log out of everything, as the PIN guarded those logins.
    Q_INVOKABLE void forget();
    // From Qt.application.active.
    Q_INVOKABLE void setActive(bool active);

signals:
    void enabledChanged();
    void lockedChanged();
    void timeoutChanged();
    void waitChanged();
    void pinForgotten();

private:
    void load();
    void storePin(const QString &pin);
    void clearPin();
    bool matches(const QString &pin) const;
    void countFailure();
    void resetFailures();
    void setLocked(bool locked);
    void lockIfAwayTooLong();

    QByteArray m_hash;
    QByteArray m_salt;
    int m_timeout = 0;
    int m_failures = 0;
    qint64 m_waitUntil = 0; // ms since the epoch
    bool m_locked = false;
    QElapsedTimer m_away;
    qint64 m_awaySince = 0; // ms since the epoch
    QTimer m_lockTimer;
    QTimer m_waitTimer;
};

#endif // FJORDTALK_APPLOCK_H
