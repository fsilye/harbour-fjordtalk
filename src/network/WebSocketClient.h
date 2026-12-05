// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_WEBSOCKETCLIENT_H
#define FJORDTALK_WEBSOCKETCLIENT_H

#include <QByteArray>
#include <QObject>
#include <QSslSocket>
#include <QUrl>

// A small WebSocket client (RFC 6455) on QSslSocket, for Mattermost's event
// stream: the opening handshake (with an Authorization header), text
// messages in either direction (fragmented ones are joined), ping/pong and
// close. FjordTalk has its own because Qt WebSockets is not part of the
// Sailfish OS platform apps can rely on.
class WebSocketClient : public QObject
{
    Q_OBJECT

public:
    explicit WebSocketClient(QObject *parent = nullptr);
    ~WebSocketClient() override;

    // ws:// or wss:// URL; authorization is the Authorization header value.
    void open(const QUrl &url, const QByteArray &authorization);
    void close();
    // Cuts the connection at once (a dead one cannot say goodbye); closed() follows.
    void drop();
    bool isOpen() const;
    void sendText(const QString &text);
    void ping();

signals:
    void opened();
    void textReceived(const QString &text);
    // Any frame from the server, e.g. a pong: the connection is alive.
    void activity();
    void closed();

private:
    void onTransportReady();
    void onReadyRead();
    void onDisconnected();
    bool readHandshake();
    bool expectedAccept(const QByteArray &response) const;
    void readFrames();
    bool takeFrame(bool *fin, int *opcode, QByteArray *payload);
    void handleFrame(bool fin, int opcode, const QByteArray &payload);
    void sendFrame(int opcode, const QByteArray &payload);
    void fail();

    QSslSocket m_socket;
    QUrl m_url;
    QByteArray m_authorization;
    QByteArray m_key;
    QByteArray m_buffer;
    QByteArray m_fragments;
    bool m_handshakeDone = false;
    bool m_open = false;
    bool m_failing = false; // closed() is on its way
    int m_attempt = 0;      // a failure of an earlier open() is ignored
};

#endif // FJORDTALK_WEBSOCKETCLIENT_H
