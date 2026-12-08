// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "EventStream.h"
#include "WebSocketClient.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QThread>

namespace {

QUrl socketUrl(const QUrl &server)
{
    QUrl url(server);
    url.setScheme(url.scheme() == QLatin1String("http") ? QStringLiteral("ws")
                                                        : QStringLiteral("wss"));
    url.setPath(url.path() + QStringLiteral("/api/v4/websocket"));
    return url;
}

QThread *s_socketThread = nullptr;

// When the app ends. Not for long: see the rule in EventStream.h.
void stopSocketThread()
{
    const unsigned long PatienceMs = 1000;
    s_socketThread->quit();
    if (s_socketThread->wait(PatienceMs))
        delete s_socketThread;
    s_socketThread = nullptr;
}

QThread *socketThread()
{
    if (!s_socketThread) {
        s_socketThread = new QThread;
        s_socketThread->start();
        qAddPostRoutine(stopSocketThread);
    }
    return s_socketThread;
}

} // namespace

EventStream::EventStream(QObject *parent)
    : QObject(parent)
{
    m_retry.setSingleShot(true);
    m_ping.setInterval(PingSeconds * 1000);
    connect(&m_retry, &QTimer::timeout, this, &EventStream::reopen);
    connect(&m_ping, &QTimer::timeout, this, &EventStream::beat);
}

EventStream::~EventStream()
{
    dropSocket();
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
    dropSocket();
}

void EventStream::reopen()
{
    if (m_server.isEmpty())
        return;
    m_retry.stop();
    m_alive = false;
    m_ping.start();
    createSocket();
    emit openRequested(socketUrl(m_server), "Bearer " + m_token.toUtf8());
}

void EventStream::createSocket()
{
    dropSocket();
    m_socket = new WebSocketClient;
    m_socket->moveToThread(socketThread());
    connect(this, &EventStream::openRequested, m_socket, &WebSocketClient::open);
    connect(this, &EventStream::textRequested, m_socket, &WebSocketClient::sendText);
    connect(this, &EventStream::pingRequested, m_socket, &WebSocketClient::ping);
    const int attempt = m_attempt;
    const auto ifCurrent = [this, attempt](void (EventStream::*handler)()) {
        return [this, attempt, handler]() {
            if (attempt == m_attempt)
                (this->*handler)();
        };
    };
    connect(m_socket, &WebSocketClient::opened, this, ifCurrent(&EventStream::onOpened));
    connect(m_socket, &WebSocketClient::activity, this, ifCurrent(&EventStream::heard));
    connect(m_socket, &WebSocketClient::closed, this, ifCurrent(&EventStream::onClosed));
    connect(m_socket, &WebSocketClient::textReceived, this, [this, attempt](const QString &text) {
        if (attempt == m_attempt)
            onText(text);
    });
}

// It ends in its own thread; nothing here waits for that.
void EventStream::dropSocket()
{
    ++m_attempt;
    m_open = false;
    if (!m_socket)
        return;
    disconnect(this, nullptr, m_socket, nullptr);
    m_socket->deleteLater();
    m_socket = nullptr;
}

bool EventStream::isOpen() const
{
    return m_open;
}

void EventStream::send(const QString &action, const QJsonObject &data)
{
    const QJsonObject message{{QStringLiteral("action"), action},
                              {QStringLiteral("seq"), ++m_seq},
                              {QStringLiteral("data"), data}};
    emit textRequested(QString::fromUtf8(QJsonDocument(message).toJson(QJsonDocument::Compact)));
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
    emit pingRequested();
    return silence > 3 * PingSeconds * 1000;
}

void EventStream::heard()
{
    m_alive = true;
    m_lastHeard = QDateTime::currentMSecsSinceEpoch();
}

void EventStream::onOpened()
{
    m_open = true;
    heard();
    m_wait = RetrySeconds;
    emit connected();
}

void EventStream::onClosed()
{
    m_open = false;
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
        dropSocket(); // a dead one cannot say goodbye
        onClosed();
        return;
    }
    m_alive = false;
    emit pingRequested();
}
