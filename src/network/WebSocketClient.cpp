// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "WebSocketClient.h"
#include "core/RandomBytes.h"

#include <QCryptographicHash>
#include <QTimer>

namespace {

enum Opcode { Continuation = 0x0, Text = 0x1, Binary = 0x2, Close = 0x8, Ping = 0x9, Pong = 0xA };

const QByteArray AcceptGuid = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
const QByteArray HeaderEnd = "\r\n\r\n";

QByteArray handshakeRequest(const QUrl &url, const QByteArray &key, const QByteArray &auth)
{
    const QByteArray host = url.port() > 0 ? url.host().toUtf8() + ':' + QByteArray::number(url.port())
                                           : url.host().toUtf8();
    QByteArray request = "GET " + url.path(QUrl::FullyEncoded).toUtf8() + " HTTP/1.1\r\n";
    request += "Host: " + host + "\r\n";
    request += "Upgrade: websocket\r\nConnection: Upgrade\r\n";
    request += "Sec-WebSocket-Key: " + key + "\r\nSec-WebSocket-Version: 13\r\n";
    request += "User-Agent: FjordTalk (Sailfish OS)\r\n";
    if (!auth.isEmpty())
        request += "Authorization: " + auth + "\r\n";
    return request + "\r\n";
}

// Big-endian bytes of value.
QByteArray bigEndian(quint64 value, int bytes)
{
    QByteArray out(bytes, '\0');
    for (int i = bytes - 1; i >= 0; --i, value >>= 8)
        out[i] = char(value & 0xFF);
    return out;
}

quint64 readBigEndian(const QByteArray &data, int from, int bytes)
{
    quint64 value = 0;
    for (int i = 0; i < bytes; ++i)
        value = (value << 8) | quint8(data.at(from + i));
    return value;
}

// Payload length field: 7 bits, or 126 + 16 bits, or 127 + 64 bits.
QByteArray lengthField(quint64 length, bool masked)
{
    const char mask = masked ? char(0x80) : char(0);
    if (length < 126)
        return QByteArray(1, char(mask | char(length)));
    if (length <= 0xFFFF)
        return QByteArray(1, char(mask | 126)) + bigEndian(length, 2);
    return QByteArray(1, char(mask | 127)) + bigEndian(length, 8);
}

} // namespace

WebSocketClient::WebSocketClient(QObject *parent)
    : QObject(parent)
{
    connect(&m_socket, &QSslSocket::encrypted, this, &WebSocketClient::onTransportReady);
    connect(&m_socket, &QSslSocket::readyRead, this, &WebSocketClient::onReadyRead);
    connect(&m_socket, &QSslSocket::disconnected, this, &WebSocketClient::onDisconnected);
    connect(&m_socket, static_cast<void (QAbstractSocket::*)(QAbstractSocket::SocketError)>(
                           &QAbstractSocket::error),
            this, &WebSocketClient::fail);
}

void WebSocketClient::open(const QUrl &url, const QByteArray &authorization)
{
    ++m_attempt;
    m_failing = false;
    m_socket.blockSignals(true); // dropping an old connection is not a new failure
    m_socket.abort();
    m_socket.blockSignals(false);
    m_url = url;
    m_authorization = authorization;
    m_buffer.clear();
    m_fragments.clear();
    m_handshakeDone = m_open = false;
    const bool secure = url.scheme() == QLatin1String("wss");
    if (secure) {
        m_socket.connectToHostEncrypted(url.host(), quint16(url.port(443)));
    } else {
        m_socket.connectToHost(url.host(), quint16(url.port(80)));
        connect(&m_socket, &QSslSocket::connected, this, &WebSocketClient::onTransportReady,
                Qt::UniqueConnection);
    }
}

void WebSocketClient::close()
{
    if (m_open)
        sendFrame(Close, QByteArray());
    m_open = false;
    m_socket.disconnectFromHost();
}

void WebSocketClient::drop()
{
    fail();
}

bool WebSocketClient::isOpen() const
{
    return m_open;
}

void WebSocketClient::sendText(const QString &text)
{
    if (m_open)
        sendFrame(Text, text.toUtf8());
}

void WebSocketClient::ping()
{
    if (m_open)
        sendFrame(Ping, QByteArray());
}

void WebSocketClient::onTransportReady()
{
    m_key = randomBytes(16).toBase64();
    m_socket.write(handshakeRequest(m_url, m_key, m_authorization));
}

void WebSocketClient::onReadyRead()
{
    m_buffer.append(m_socket.readAll());
    if (!m_handshakeDone && !readHandshake())
        return;
    readFrames();
}

void WebSocketClient::onDisconnected()
{
    const bool wasOpen = m_open || m_handshakeDone;
    m_open = m_handshakeDone = false;
    if (wasOpen)
        emit closed();
}

// The server's answer must be "101" with the Sec-WebSocket-Accept for our key.
bool WebSocketClient::readHandshake()
{
    const int end = m_buffer.indexOf(HeaderEnd);
    if (end < 0)
        return false;
    const QByteArray response = m_buffer.left(end);
    m_buffer.remove(0, end + HeaderEnd.size());
    if (!response.startsWith("HTTP/1.1 101") || !expectedAccept(response)) {
        fail();
        return false;
    }
    m_handshakeDone = m_open = true;
    emit opened();
    return true;
}

bool WebSocketClient::expectedAccept(const QByteArray &response) const
{
    const QByteArray accept =
        QCryptographicHash::hash(m_key + AcceptGuid, QCryptographicHash::Sha1).toBase64();
    for (const QByteArray &line : response.split('\n')) {
        const int colon = line.indexOf(':');
        if (colon > 0 && line.left(colon).trimmed().toLower() == "sec-websocket-accept")
            return line.mid(colon + 1).trimmed() == accept;
    }
    return false;
}

void WebSocketClient::readFrames()
{
    bool fin = false;
    int opcode = 0;
    QByteArray payload;
    while (m_open && takeFrame(&fin, &opcode, &payload))
        handleFrame(fin, opcode, payload);
}

// Takes one whole frame off the buffer, or returns false if it is not all here.
bool WebSocketClient::takeFrame(bool *fin, int *opcode, QByteArray *payload)
{
    if (m_buffer.size() < 2)
        return false;
    const quint8 b0 = quint8(m_buffer.at(0));
    const quint8 b1 = quint8(m_buffer.at(1));
    const bool masked = b1 & 0x80;
    quint64 length = b1 & 0x7F;
    const int extra = length == 126 ? 2 : length == 127 ? 8 : 0;
    const int header = 2 + extra;
    if (m_buffer.size() < header)
        return false;
    if (extra > 0)
        length = readBigEndian(m_buffer, 2, extra);
    const int maskBytes = masked ? 4 : 0;
    if (quint64(m_buffer.size()) < quint64(header + maskBytes) + length)
        return false;
    *payload = m_buffer.mid(header + maskBytes, int(length));
    for (int i = 0; masked && i < payload->size(); ++i)
        (*payload)[i] = char((*payload)[i] ^ m_buffer.at(header + (i % 4)));
    m_buffer.remove(0, header + maskBytes + int(length));
    *fin = b0 & 0x80;
    *opcode = b0 & 0x0F;
    return true;
}

void WebSocketClient::handleFrame(bool fin, int opcode, const QByteArray &payload)
{
    emit activity();
    switch (opcode) {
    case Text:
    case Binary:
    case Continuation:
        m_fragments.append(payload);
        if (fin) {
            const QByteArray message = m_fragments;
            m_fragments.clear();
            emit textReceived(QString::fromUtf8(message));
        }
        break;
    case Ping:
        sendFrame(Pong, payload);
        break;
    case Close:
        close();
        break;
    default:
        break; // Pong: activity() was enough
    }
}

// Client frames are always masked (RFC 6455, 5.3).
void WebSocketClient::sendFrame(int opcode, const QByteArray &payload)
{
    const QByteArray mask = randomBytes(4);
    QByteArray frame(1, char(0x80 | opcode));
    frame += lengthField(quint64(payload.size()), true);
    frame += mask;
    for (int i = 0; i < payload.size(); ++i)
        frame.append(char(payload.at(i) ^ mask.at(i % 4)));
    m_socket.write(frame);
}

// Connecting, the handshake or the connection failed: always reported, so
// the owner can try again.
// Called from the socket's own signals (error, readyRead): aborting it there
// is unsafe for QSslSocket, so it happens - and closed() is emitted - on the
// next turn of the event loop. Repeated failures are reported once.
void WebSocketClient::fail()
{
    m_open = m_handshakeDone = false;
    if (m_failing)
        return;
    m_failing = true;
    const int attempt = m_attempt;
    QTimer::singleShot(0, this, [this, attempt]() {
        if (attempt != m_attempt)
            return; // a new connection was opened meanwhile
        m_failing = false;
        m_socket.abort();
        emit closed();
    });
}

WebSocketClient::~WebSocketClient()
{
    m_socket.disconnect(this); // no signals into a half-destroyed object
    m_socket.abort();
}
