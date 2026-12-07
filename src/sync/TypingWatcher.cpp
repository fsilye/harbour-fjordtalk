// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "TypingWatcher.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QJsonDocument>
#include <QStringList>

namespace {

QUrl socketUrl(const QUrl &server)
{
    QUrl url(server);
    url.setScheme(url.scheme() == QLatin1String("http") ? QStringLiteral("ws")
                                                        : QStringLiteral("wss"));
    url.setPath(url.path() + QStringLiteral("/api/v4/websocket"));
    return url;
}

QString stringAt(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

// Posts and drafts come as JSON inside a string.
QJsonObject embedded(const QJsonObject &data, const char *key)
{
    return QJsonDocument::fromJson(stringAt(data, key).toUtf8()).object();
}

} // namespace

TypingWatcher::TypingWatcher(ApiClient *api, UserDirectory *users, QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_users(users)
{
    m_retry.setSingleShot(true);
    m_retry.setInterval(RetrySeconds * 1000);
    m_ping.setInterval(PingSeconds * 1000);
    m_expire.setInterval(1000);
    connect(&m_retry, &QTimer::timeout, this, &TypingWatcher::connectNow);
    connect(&m_ping, &QTimer::timeout, this, &TypingWatcher::beat);
    connect(&m_expire, &QTimer::timeout, this, &TypingWatcher::expire);
    connect(&m_socket, &WebSocketClient::opened, this, &TypingWatcher::onOpened);
    connect(&m_socket, &WebSocketClient::activity, this, [this]() { m_alive = true; });
    connect(&m_socket, &WebSocketClient::closed, this, &TypingWatcher::onClosed);
    connect(&m_socket, &WebSocketClient::textReceived, this, &TypingWatcher::onText);
}

// The socket must not reach this object while its timers are destroyed.
TypingWatcher::~TypingWatcher()
{
    m_socket.disconnect(this);
}

QString TypingWatcher::typingText() const
{
    QStringList names;
    for (auto it = m_typing.constBegin(); it != m_typing.constEnd(); ++it) {
        const QString name = m_users->username(it.key());
        if (!name.isEmpty())
            names.append(name);
    }
    names.sort();
    if (names.isEmpty())
        return QString();
    if (names.size() == 1)
        return tr("%1 is typing...").arg(names.first());
    if (names.size() == 2)
        return tr("%1 and %2 are typing...").arg(names.at(0), names.at(1));
    return tr("Several people are typing...");
}

void TypingWatcher::setUserId(const QString &userId)
{
    m_userId = userId;
}

int TypingWatcher::watch(const QString &channelId)
{
    stop();
    if (!channelId.isEmpty() && m_api->server().isValid()) {
        m_channelId = channelId;
        connectNow();
    }
    return ++m_ticket;
}

void TypingWatcher::leave(int ticket)
{
    if (ticket == m_ticket)
        stop();
}

void TypingWatcher::wake()
{
    connectNow();
}

void TypingWatcher::stop()
{
    m_channelId.clear();
    m_retry.stop();
    m_ping.stop();
    m_expire.stop();
    m_socket.close();
    if (!m_typing.isEmpty()) {
        m_typing.clear();
        emit typingChanged();
    }
}

void TypingWatcher::sendTyping(const QString &parentId)
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (m_channelId.isEmpty() || !m_socket.isOpen() || now - m_lastSent < SendEverySeconds * 1000)
        return;
    m_lastSent = now;
    QJsonObject data{{QStringLiteral("channel_id"), m_channelId},
                     {QStringLiteral("parent_id"), parentId}};
    QJsonObject action{{QStringLiteral("action"), QStringLiteral("user_typing")},
                       {QStringLiteral("seq"), ++m_seq},
                       {QStringLiteral("data"), data}};
    m_socket.sendText(QString::fromUtf8(QJsonDocument(action).toJson(QJsonDocument::Compact)));
}

void TypingWatcher::connectNow()
{
    if (m_channelId.isEmpty())
        return;
    m_retry.stop();
    m_alive = false;
    m_ping.start();
    m_socket.open(socketUrl(m_api->server()), "Bearer " + m_api->token().toUtf8());
}

void TypingWatcher::onOpened()
{
    m_alive = true;
    emit connected();
}

// Also ends an attempt to connect that gets no answer.
void TypingWatcher::beat()
{
    if (!m_alive) {
        m_socket.drop(); // onClosed() follows
        return;
    }
    m_alive = false;
    m_socket.ping();
}

// Only while a chat is watched: try again after a moment.
void TypingWatcher::onClosed()
{
    m_ping.stop();
    if (!m_channelId.isEmpty())
        m_retry.start();
}

void TypingWatcher::onText(const QString &text)
{
    const QJsonObject message = QJsonDocument::fromJson(text.toUtf8()).object();
    const QString event = stringAt(message, "event");
    const QJsonObject data = message.value(QStringLiteral("data")).toObject();
    const QJsonObject broadcast = message.value(QStringLiteral("broadcast")).toObject();
    if (event == QLatin1String("typing") && stringAt(broadcast, "channel_id") == m_channelId)
        someoneTyping(stringAt(data, "user_id"));
    if (event.startsWith(QLatin1String("draft_")))
        passOnDraft(event, data);
    if (event.startsWith(QLatin1String("post")))
        passOnPost(event, embedded(data, "post"));
}

// posted, post_edited or post_deleted; others have no post.
void TypingWatcher::passOnPost(const QString &event, const QJsonObject &post)
{
    if (stringAt(post, "channel_id") != m_channelId)
        return;
    if (event == QLatin1String("posted"))
        stopShowing(stringAt(post, "user_id"));
    emit postEvent(event, post);
}

// draft_created, draft_updated or draft_deleted, of any chat.
void TypingWatcher::passOnDraft(const QString &event, const QJsonObject &data)
{
    emit draftEvent(embedded(data, "draft"), event == QLatin1String("draft_deleted"));
}

void TypingWatcher::someoneTyping(const QString &userId)
{
    if (userId.isEmpty() || userId == m_userId)
        return;
    const bool known = m_typing.contains(userId);
    m_typing.insert(userId, QDateTime::currentMSecsSinceEpoch() + TypingSeconds * 1000);
    m_expire.start();
    if (!known)
        m_users->resolve(QStringList(userId), [this]() { emit typingChanged(); });
}

void TypingWatcher::stopShowing(const QString &userId)
{
    if (m_typing.remove(userId) > 0)
        emit typingChanged();
}

void TypingWatcher::expire()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    bool changed = false;
    for (auto it = m_typing.begin(); it != m_typing.end();) {
        changed = changed || it.value() <= now;
        it = it.value() <= now ? m_typing.erase(it) : it + 1;
    }
    if (m_typing.isEmpty())
        m_expire.stop();
    if (changed)
        emit typingChanged();
}
