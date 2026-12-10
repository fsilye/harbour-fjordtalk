// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "AppLock.h"
#include "auth/AccountStore.h"
#include "core/RandomBytes.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QMessageAuthenticationCode>
#include <QRegularExpression>
#include <QSettings>

namespace {

const QString Group = QStringLiteral("appLock");
const QString HashKey = QStringLiteral("appLock/hash");
const QString SaltKey = QStringLiteral("appLock/salt");
const QString TimeoutKey = QStringLiteral("appLock/timeout");
const QString FailuresKey = QStringLiteral("appLock/failures");
const QString WaitUntilKey = QStringLiteral("appLock/waitUntil");
const int Rounds = 20000;
const int FreeTries = 5;
const int FirstWaitSeconds = 30;
const int MaxDoublings = 5;

QSettings *openSettings()
{
    return new QSettings(AccountStore::settingsPath(), QSettings::IniFormat);
}

// PBKDF2-HMAC-SHA256 (RFC 8018), one 32-byte block.
QByteArray pbkdf2(const QByteArray &password, const QByteArray &salt)
{
    QMessageAuthenticationCode mac(QCryptographicHash::Sha256, password);
    mac.addData(salt + QByteArray::fromHex("00000001"));
    QByteArray u = mac.result();
    QByteArray key = u;
    for (int round = 1; round < Rounds; ++round) {
        mac.reset();
        mac.addData(u);
        u = mac.result();
        for (int i = 0; i < key.size(); ++i)
            key[i] = key.at(i) ^ u.at(i);
    }
    return key;
}

// Takes as long for a wrong first byte as for a wrong last one.
bool sameBytes(const QByteArray &a, const QByteArray &b)
{
    if (a.size() != b.size())
        return false;
    char difference = 0;
    for (int i = 0; i < a.size(); ++i)
        difference |= a.at(i) ^ b.at(i);
    return difference == 0;
}

qint64 now()
{
    return QDateTime::currentMSecsSinceEpoch();
}

} // namespace

AppLock::AppLock(QObject *parent)
    : QObject(parent)
{
    load();
    m_locked = enabled();
    m_lockTimer.setSingleShot(true);
    connect(&m_lockTimer, &QTimer::timeout, this, [this] { setLocked(true); });
    m_waitTimer.setInterval(1000);
    connect(&m_waitTimer, &QTimer::timeout, this, [this] {
        if (waitSeconds() == 0)
            m_waitTimer.stop();
        emit waitChanged();
    });
    if (waitSeconds() > 0)
        m_waitTimer.start();
}

void AppLock::load()
{
    QScopedPointer<QSettings> settings(openSettings());
    m_hash = QByteArray::fromBase64(settings->value(HashKey).toByteArray());
    m_salt = QByteArray::fromBase64(settings->value(SaltKey).toByteArray());
    m_timeout = settings->value(TimeoutKey, 0).toInt();
    m_failures = settings->value(FailuresKey, 0).toInt();
    m_waitUntil = settings->value(WaitUntilKey, 0).toLongLong();
}

bool AppLock::enabled() const
{
    return !m_hash.isEmpty();
}

bool AppLock::locked() const
{
    return m_locked;
}

int AppLock::timeout() const
{
    return m_timeout;
}

void AppLock::setTimeout(int seconds)
{
    if (seconds < 0 || seconds == m_timeout)
        return;
    m_timeout = seconds;
    QScopedPointer<QSettings>(openSettings())->setValue(TimeoutKey, seconds);
    emit timeoutChanged();
}

int AppLock::waitSeconds() const
{
    const qint64 left = m_waitUntil - now();
    return left > 0 ? int((left + 999) / 1000) : 0;
}

bool AppLock::isValidPin(const QString &pin)
{
    static const QRegularExpression digits(QStringLiteral("^[0-9]{4,8}$"));
    return digits.match(pin).hasMatch();
}

bool AppLock::check(const QString &pin)
{
    if (!enabled() || waitSeconds() > 0)
        return false;
    if (!matches(pin)) {
        countFailure();
        return false;
    }
    resetFailures();
    return true;
}

bool AppLock::unlock(const QString &pin)
{
    if (!check(pin))
        return false;
    setLocked(false);
    return true;
}

bool AppLock::turnOn(const QString &pin)
{
    if (enabled() || !isValidPin(pin))
        return false;
    storePin(pin);
    emit enabledChanged();
    return true;
}

bool AppLock::turnOff(const QString &pin)
{
    if (!check(pin))
        return false;
    clearPin();
    return true;
}

bool AppLock::changePin(const QString &current, const QString &pin)
{
    if (!isValidPin(pin) || !check(current))
        return false;
    storePin(pin);
    return true;
}

void AppLock::forget()
{
    clearPin();
    emit pinForgotten();
}

void AppLock::clearPin()
{
    QScopedPointer<QSettings>(openSettings())->remove(Group);
    m_hash.clear();
    m_salt.clear();
    m_failures = 0;
    m_waitUntil = 0;
    m_timeout = 0;
    setLocked(false);
    emit enabledChanged();
    emit timeoutChanged();
    emit waitChanged();
}

void AppLock::setActive(bool active)
{
    if (active) {
        m_lockTimer.stop();
        lockIfAwayTooLong();
        m_away.invalidate();
        return;
    }
    if (!enabled() || m_locked)
        return;
    m_away.start();
    m_awaySince = now();
    if (m_timeout == 0)
        setLocked(true);
    else
        m_lockTimer.start(m_timeout * 1000);
}

// The steady clock does not run while the phone sleeps, the wall clock
// may be set back; either one long enough locks.
void AppLock::lockIfAwayTooLong()
{
    if (!enabled() || !m_away.isValid())
        return;
    const qint64 away = qMax(m_away.elapsed(), now() - m_awaySince);
    if (away >= qint64(m_timeout) * 1000)
        setLocked(true);
}

void AppLock::storePin(const QString &pin)
{
    m_salt = randomBytes(16);
    m_hash = pbkdf2(pin.toUtf8(), m_salt);
    QScopedPointer<QSettings> settings(openSettings());
    settings->setValue(SaltKey, m_salt.toBase64());
    settings->setValue(HashKey, m_hash.toBase64());
}

bool AppLock::matches(const QString &pin) const
{
    return isValidPin(pin) && sameBytes(pbkdf2(pin.toUtf8(), m_salt), m_hash);
}

void AppLock::countFailure()
{
    ++m_failures;
    QScopedPointer<QSettings> settings(openSettings());
    settings->setValue(FailuresKey, m_failures);
    if (m_failures < FreeTries)
        return;
    const int doublings = qMin(m_failures - FreeTries, MaxDoublings);
    m_waitUntil = now() + qint64(FirstWaitSeconds << doublings) * 1000;
    settings->setValue(WaitUntilKey, m_waitUntil);
    m_waitTimer.start();
    emit waitChanged();
}

void AppLock::resetFailures()
{
    if (m_failures == 0)
        return;
    m_failures = 0;
    m_waitUntil = 0;
    QScopedPointer<QSettings> settings(openSettings());
    settings->remove(FailuresKey);
    settings->remove(WaitUntilKey);
}

void AppLock::setLocked(bool locked)
{
    if (m_locked == locked)
        return;
    m_locked = locked;
    emit lockedChanged();
}
