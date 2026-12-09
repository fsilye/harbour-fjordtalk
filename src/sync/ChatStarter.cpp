// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ChatStarter.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QJsonArray>
#include <QJsonObject>

namespace {

const QString DirectPath = QStringLiteral("/api/v4/channels/direct");
const QString GroupPath = QStringLiteral("/api/v4/channels/group");

QJsonArray idArray(const QStringList &ids)
{
    QJsonArray array;
    for (const QString &id : ids)
        array.append(id);
    return array;
}

} // namespace

ChatStarter::ChatStarter(ApiClient *api, UserDirectory *users, QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_users(users)
{
}

bool ChatStarter::busy() const
{
    return m_busy;
}

void ChatStarter::setUserId(const QString &userId)
{
    m_userId = userId;
    cancel();
}

void ChatStarter::start(const QStringList &userIds)
{
    if (m_busy || userIds.isEmpty())
        return;
    const int request = ++m_request;
    setBusy(true);
    const QStringList members = QStringList{m_userId} + userIds;
    m_api->post(userIds.size() == 1 ? DirectPath : GroupPath, idArray(members),
                [this, userIds, request](const ApiResponse &response) {
                    onChannel(response, userIds, request);
                });
}

void ChatStarter::cancel()
{
    ++m_request;
    setBusy(false);
}

void ChatStarter::onChannel(const ApiResponse &response, const QStringList &userIds,
                            int request)
{
    if (request != m_request)
        return;
    setBusy(false);
    const QJsonObject channel = response.json.object();
    const QString channelId = channel.value(QStringLiteral("id")).toString();
    if (!response.ok() || channelId.isEmpty()) {
        emit failed(tr("Could not start the chat: %1").arg(response.error.message));
        return;
    }
    const QString type = userIds.size() == 1 ? QStringLiteral("D") : QStringLiteral("G");
    showInLists(type, type == QLatin1String("D") ? userIds.first() : channelId);
    emit started(channelId, nameOf(channel, userIds), type);
}

// A closed direct or group message would stay hidden on the user's devices.
void ChatStarter::showInLists(const QString &type, const QString &name)
{
    const QJsonObject preference{
        {QStringLiteral("user_id"), m_userId},
        {QStringLiteral("category"), type == QLatin1String("D")
                                         ? QStringLiteral("direct_channel_show")
                                         : QStringLiteral("group_channel_show")},
        {QStringLiteral("name"), name},
        {QStringLiteral("value"), QStringLiteral("true")}};
    m_api->put(QStringLiteral("/api/v4/users/me/preferences"), QJsonArray{preference},
               [](const ApiResponse &) {});
}

QString ChatStarter::nameOf(const QJsonObject &channel, const QStringList &userIds) const
{
    if (userIds.size() == 1) {
        const QString username = m_users->username(userIds.first());
        if (!username.isEmpty())
            return username;
    }
    return channel.value(QStringLiteral("display_name")).toString();
}

void ChatStarter::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}
