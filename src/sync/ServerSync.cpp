// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ServerSync.h"

#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>

namespace {

const QString TeamsPath = QStringLiteral("/api/v4/users/me/teams");

QJsonValue parseJson(const QString &text)
{
    const QJsonDocument document = QJsonDocument::fromJson(text.toUtf8());
    return document.isArray() ? QJsonValue(document.array()) : QJsonValue(document.object());
}

// Mattermost sends post and reaction as JSON inside a string.
QJsonObject eventData(const QJsonObject &message)
{
    QJsonObject data = message.value(QStringLiteral("data")).toObject();
    // Which channel an event such as "typing" is about.
    const QString channelId = message.value(QStringLiteral("broadcast")).toObject()
                                  .value(QStringLiteral("channel_id")).toString();
    if (!channelId.isEmpty() && !data.contains(QStringLiteral("channel_id")))
        data.insert(QStringLiteral("channel_id"), channelId);
    for (const QString &key : {QStringLiteral("post"), QStringLiteral("reaction"),
                               QStringLiteral("mentions")}) {
        if (data.value(key).isString())
            data.insert(key, parseJson(data.value(key).toString()));
    }
    return data;
}

QUrl socketUrl(const QString &server)
{
    QUrl url(server);
    url.setScheme(url.scheme() == QLatin1String("http") ? QStringLiteral("ws")
                                                        : QStringLiteral("wss"));
    url.setPath(url.path() + QStringLiteral("/api/v4/websocket"));
    return url;
}

int sum(const QHash<QString, int> &counts)
{
    int total = 0;
    for (int count : counts)
        total += count;
    return total;
}

bool appInFront()
{
    return QGuiApplication::applicationState() == Qt::ApplicationActive;
}

} // namespace

ServerSync::ServerSync(const Account &account, QObject *parent)
    : QObject(parent)
    , m_account(account)
{
    m_api.setServer(QUrl(account.server));
    m_api.setToken(account.token);
    m_reconnect.setSingleShot(true);
    connect(&m_reconnect, &QTimer::timeout, this, &ServerSync::connectNow);
    m_watchdog.setInterval(PingSeconds * 1000);
    connect(&m_watchdog, &QTimer::timeout, this, &ServerSync::checkAlive);
    connect(&m_socket, &WebSocketClient::opened, this, &ServerSync::onOpened);
    connect(&m_socket, &WebSocketClient::closed, this, &ServerSync::onClosed);
    connect(&m_socket, &WebSocketClient::textReceived, this, &ServerSync::onText);
    connect(&m_socket, &WebSocketClient::activity, this,
            [this]() { m_lastActivity = QDateTime::currentDateTime(); });
}

// The socket must not reach onClosed() while the timers are being destroyed.
ServerSync::~ServerSync()
{
    m_socket.disconnect(this);
    m_reconnect.stop();
    m_watchdog.stop();
}

const Account &ServerSync::account() const
{
    return m_account;
}

bool ServerSync::connected() const
{
    return m_connected;
}

int ServerSync::unreadCount() const
{
    return sum(m_unread);
}

int ServerSync::mentionCount() const
{
    return sum(m_mentions);
}

const QHash<QString, int> &ServerSync::unreadByChannel() const
{
    return m_unread;
}

const QHash<QString, int> &ServerSync::mentionsByChannel() const
{
    return m_mentions;
}

void ServerSync::start()
{
    connectNow();
}

// Mattermost's "user_typing" action; the other apps show "... is typing".
void ServerSync::sendTyping(const QString &channelId, const QString &parentId)
{
    QJsonObject data;
    data.insert(QStringLiteral("channel_id"), channelId);
    data.insert(QStringLiteral("parent_id"), parentId);
    QJsonObject action;
    action.insert(QStringLiteral("action"), QStringLiteral("user_typing"));
    action.insert(QStringLiteral("seq"), ++m_seq);
    action.insert(QStringLiteral("data"), data);
    m_socket.sendText(QString::fromUtf8(QJsonDocument(action).toJson(QJsonDocument::Compact)));
}

void ServerSync::setViewingChannel(const QString &channelId)
{
    m_viewing = channelId;
    if (!channelId.isEmpty())
        clearChannel(channelId);
}

void ServerSync::connectNow()
{
    m_socket.open(socketUrl(m_account.server), "Bearer " + m_account.token.toUtf8());
}

void ServerSync::onOpened()
{
    m_connected = true;
    m_backoffSeconds = 1;
    m_lastActivity = QDateTime::currentDateTime();
    m_watchdog.start();
    emit stateChanged();
    refreshCounts();
}

// Tries again after 1, 2, 4 ... up to MaxBackoffSeconds.
void ServerSync::onClosed()
{
    const bool wasConnected = m_connected;
    m_connected = false;
    m_watchdog.stop();
    if (wasConnected)
        emit stateChanged();
    m_reconnect.start(m_backoffSeconds * 1000);
    m_backoffSeconds = qMin(m_backoffSeconds * 2, MaxBackoffSeconds);
}

void ServerSync::onText(const QString &text)
{
    const QJsonObject message = QJsonDocument::fromJson(text.toUtf8()).object();
    const QString type = message.value(QStringLiteral("event")).toString();
    if (type.isEmpty())
        return; // a reply to something we sent
    const QJsonObject data = eventData(message);
    if (type == QLatin1String("posted"))
        onPosted(data, data.value(QStringLiteral("post")).toObject());
    else if (type == QLatin1String("channel_viewed"))
        clearChannel(data.value(QStringLiteral("channel_id")).toString());
    else if (type == QLatin1String("multiple_channels_viewed"))
        for (const QString &id : data.value(QStringLiteral("channel_times")).toObject().keys())
            clearChannel(id);
    emit eventReceived(type, data);
}

// A silent connection may be dead without anyone noticing: drop it.
void ServerSync::checkAlive()
{
    if (m_lastActivity.secsTo(QDateTime::currentDateTime()) > SilentSeconds)
        m_socket.drop();
    else
        m_socket.ping();
}

void ServerSync::refreshCounts()
{
    const int generation = ++m_countGeneration;
    m_pendingCounts = 0;
    m_newUnread.clear();
    m_newMentions.clear();
    beginCount();
    m_api.get(TeamsPath, [this, generation](const ApiResponse &response) {
        if (generation != m_countGeneration)
            return;
        for (const QJsonValue &team : response.json.array())
            countTeam(team.toObject().value(QStringLiteral("id")).toString(), generation);
        endCount();
    });
}

void ServerSync::countTeam(const QString &teamId, int generation)
{
    beginCount();
    m_api.get(QStringLiteral("/api/v4/users/me/teams/%1/channels").arg(teamId),
              [this, teamId, generation](const ApiResponse &response) {
                  if (generation != m_countGeneration)
                      return;
                  if (response.ok())
                      countMembers(teamId, Channel::listFromJson(response.json.array()),
                                   generation);
                  endCount();
              });
}

void ServerSync::countMembers(const QString &teamId, const QVector<Channel> &channels,
                              int generation)
{
    beginCount();
    m_api.get(QStringLiteral("/api/v4/users/me/teams/%1/channels/members").arg(teamId),
              [this, channels, generation](const ApiResponse &response) {
                  if (generation != m_countGeneration)
                      return;
                  for (const Channel &channel :
                       Channel::joinedOnly(channels, response.json.array())) {
                      if (channel.unreadCount > 0) {
                          m_newUnread.insert(channel.id, channel.unreadCount);
                          m_newMentions.insert(channel.id, channel.mentionCount);
                      }
                  }
                  endCount();
              });
}

// Someone else's post counts as unread unless its chat is on screen.
void ServerSync::onPosted(const QJsonObject &data, const QJsonObject &post)
{
    const QString channelId = post.value(QStringLiteral("channel_id")).toString();
    if (post.value(QStringLiteral("user_id")).toString() == m_account.userId)
        return;
    if (channelId == m_viewing && appInFront())
        return;
    m_unread[channelId] += 1;
    for (const QJsonValue &mentioned : data.value(QStringLiteral("mentions")).toArray()) {
        if (mentioned.toString() == m_account.userId)
            m_mentions[channelId] += 1;
    }
    emit countsChanged();
}

void ServerSync::clearChannel(const QString &channelId)
{
    if (m_unread.remove(channelId) + m_mentions.remove(channelId) > 0)
        emit countsChanged();
}

void ServerSync::beginCount()
{
    ++m_pendingCounts;
}

// When the last request of a count is in, the new counts replace the old.
void ServerSync::endCount()
{
    if (--m_pendingCounts > 0)
        return;
    m_unread = m_newUnread;
    m_mentions = m_newMentions;
    emit countsChanged();
}
