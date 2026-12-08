// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "EventStream.h"

#include <QDateTime>

namespace {

QUrl socketUrl(const QUrl &server)
{
    QUrl url(server);
    url.setScheme(url.scheme() == QLatin1String("http") ? QStringLiteral("ws")
                                                        : QStringLiteral("wss"));
    url.setPath(url.path() + QStringLiteral("/api/v4/websocket"));
    return url;
}

} // namespace

EventStream::EventStream(QObject *parent)
    : QObject(parent)
{
    m_retry.setSingleShot(true);
    m_ping.setInterval(PingSeconds * 1000);
    connect(&m_retry, &QTimer::timeout, this, &EventStream::reopen);
    connect(&m_ping, &QTimer::timeout, this, &EventStream::beat);
    connect(&m_socket, &WebSocketClient::opened, this, &EventStream::onOpened);
    connect(&m_socket, &WebSocketClient::activity, this, &EventStream::heard);
    connect(&m_socket, &WebSocketClient::closed, this, &EventStream::onClosed);
    connect(&m_socket, &WebSocketClient::textReceived, this, &EventStream::onText);
}

// The socket must not reach this object while its timers are destroyed.
EventStream::~EventStream()
{
    m_socket.disconnect(this);
}

void EventStream::setLongestRetry(int seconds)
{
    m_longestRetry = qMax(seconds, RetrySeconds);
}

void EventStream::open(const QUrl &server, const QString &token)
{
    m_server = server;
    m_token = token;
    m_wait = RetrySeconds;
    reopen();
}

void EventStream::close()
{
    m_server.clear();
    m_retry.stop();
    m_ping.stop();
    m_socket.close();
}

void EventStream::reopen()
{
    if (m_server.isEmpty())
        return;
    m_retry.stop();
    m_alive = false;
    m_ping.start();
    m_socket.open(socketUrl(m_server), "Bearer " + m_token.toUtf8());
}

bool EventStream::isOpen() const
{
    return m_socket.isOpen();
}

void EventStream::send(const QString &action, const QJsonObject &data)
{
    const QJsonObject message{{QStringLiteral("action"), action},
                              {QStringLiteral("seq"), ++m_seq},
                              {QStringLiteral("data"), data}};
    m_socket.sendText(QString::fromUtf8(QJsonDocument(message).toJson(QJsonDocument::Compact)));
}

QJsonDocument EventStream::embedded(const QJsonObject &data, const QString &key)
{
    return QJsonDocument::fromJson(data.value(key).toString().toUtf8());
}

// A connection that answers is kept: the server shows the user as online
// after each new one.
bool EventStream::probe()
{
    if (m_retry.isActive())
        reopen();
    if (!isOpen())
        return true;
    const qint64 silence = QDateTime::currentMSecsSinceEpoch() - m_lastHeard;
    m_alive = false;
    m_ping.start();
    m_socket.ping();
    return silence > 3 * PingSeconds * 1000;
}

void EventStream::heard()
{
    m_alive = true;
    m_lastHeard = QDateTime::currentMSecsSinceEpoch();
}

void EventStream::onOpened()
{
    heard();
    m_wait = RetrySeconds;
    emit connected();
}

void EventStream::onClosed()
{
    m_ping.stop();
    if (m_server.isEmpty())
        return;
    m_retry.start(m_wait * 1000);
    m_wait = qMin(2 * m_wait, m_longestRetry);
}

void EventStream::onText(const QString &text)
{
    const QJsonObject message = QJsonDocument::fromJson(text.toUtf8()).object();
    const QString event = message.value(QStringLiteral("event")).toString();
    if (!event.isEmpty())
        emit received(event, message.value(QStringLiteral("data")).toObject(),
                      message.value(QStringLiteral("broadcast")).toObject());
}

// Also ends an attempt to connect that gets no answer.
void EventStream::beat()
{
    if (!m_alive) {
        m_socket.drop(); // onClosed() follows
        return;
    }
    m_alive = false;
    m_socket.ping();
}
