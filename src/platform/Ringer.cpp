// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Ringer.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QVariantMap>

namespace {

const QString Service = QStringLiteral("com.nokia.NonGraphicFeedback1.Backend");
const QString Path = QStringLiteral("/com/nokia/NonGraphicFeedback1");
const QString Interface = QStringLiteral("com.nokia.NonGraphicFeedback1");
const QString Event = QStringLiteral("voip_ringtone");

} // namespace

Ringer::Ringer(QObject *parent)
    : QObject(parent)
{
}

Ringer::~Ringer()
{
    if (m_eventId != 0)
        stopEvent(m_eventId);
}

bool Ringer::ringing() const
{
    return m_wanted;
}

void Ringer::start()
{
    if (m_wanted)
        return;
    m_wanted = true;
    emit ringingChanged();
    if (m_waiting || m_eventId != 0)
        return;
    QDBusMessage play = QDBusMessage::createMethodCall(Service, Path, Interface,
                                                       QStringLiteral("Play"));
    play << Event << QVariantMap();
    m_waiting = true;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(play), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, &Ringer::onPlayed);
}

void Ringer::stop()
{
    if (!m_wanted)
        return;
    m_wanted = false;
    emit ringingChanged();
    if (m_eventId != 0) {
        stopEvent(m_eventId);
        m_eventId = 0;
    }
}

// stop() may have come before the answer.
void Ringer::onPlayed(QDBusPendingCallWatcher *watcher)
{
    watcher->deleteLater();
    m_waiting = false;
    const QDBusPendingReply<quint32> reply = *watcher;
    if (reply.isError() || reply.value() == 0)
        return;
    if (m_wanted)
        m_eventId = reply.value();
    else
        stopEvent(reply.value());
}

void Ringer::stopEvent(quint32 id)
{
    QDBusMessage message = QDBusMessage::createMethodCall(Service, Path, Interface,
                                                          QStringLiteral("Stop"));
    message << id;
    QDBusConnection::systemBus().asyncCall(message);
}
