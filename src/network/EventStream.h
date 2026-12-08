// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_EVENTSTREAM_H
#define FJORDTALK_EVENTSTREAM_H

#include "network/WebSocketClient.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QUrl>

// A server's live events (Mattermost's WebSocket, /api/v4/websocket), from
// open() to close(). A dropped connection is opened again after a moment,
// also one that only looks open: the server must have answered since the
// last ping. connected() tells that something may have been missed.
class EventStream : public QObject
{
    Q_OBJECT

public:
    static constexpr int RetrySeconds = 5;
    static constexpr int PingSeconds = 30;

    explicit EventStream(QObject *parent = nullptr);
    ~EventStream() override;

    // Waits twice as long after each failed attempt, up to this. Without it
    // every wait is RetrySeconds.
    void setLongestRetry(int seconds);

    void open(const QUrl &server, const QString &token);
    void close();
    // Connects anew at once, unless it was closed.
    void reopen();
    bool isOpen() const;
    // After the phone may have slept: connects now instead of waiting longer,
    // and lets the server show that an open connection is still alive. True
    // when that is in doubt, so that something may have been missed.
    bool probe();
    void send(const QString &action, const QJsonObject &data);

    // Posts, drafts and lists come as JSON inside a string.
    static QJsonDocument embedded(const QJsonObject &data, const QString &key);

signals:
    void connected();
    void received(const QString &event, const QJsonObject &data, const QJsonObject &broadcast);

private:
    void onOpened();
    void onClosed();
    void onText(const QString &text);
    void beat();
    void heard();

    WebSocketClient m_socket;
    QTimer m_retry;
    QTimer m_ping;
    QUrl m_server; // empty: closed
    QString m_token;
    int m_longestRetry = RetrySeconds;
    int m_wait = RetrySeconds;
    int m_seq = 0;
    qint64 m_lastHeard = 0; // ms
    bool m_alive = false; // heard from the server since the last beat()
};

#endif // FJORDTALK_EVENTSTREAM_H
