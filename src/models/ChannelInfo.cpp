// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ChannelInfo.h"
#include "core/Channel.h"
#include "core/Markdown.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QDateTime>
#include <QStringList>

namespace {

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

QVariantMap channelDetails(const QJsonObject &channel)
{
    const qint64 created =
        static_cast<qint64>(channel.value(QStringLiteral("create_at")).toDouble());
    QVariantMap details;
    details.insert(QStringLiteral("type"), text(channel, "type"));
    details.insert(QStringLiteral("createdAt"), QDateTime::fromMSecsSinceEpoch(created));
    details.insert(QStringLiteral("purposeHtml"), Markdown::toStyledText(text(channel, "purpose")));
    details.insert(QStringLiteral("headerHtml"), Markdown::toStyledText(text(channel, "header")));
    return details;
}

QString fullName(const QJsonObject &user)
{
    const QStringList parts{text(user, "first_name"), text(user, "last_name")};
    return parts.join(QLatin1Char(' ')).trimmed();
}

QVariantMap userDetails(const QJsonObject &user)
{
    QVariantMap details;
    details.insert(QStringLiteral("username"), text(user, "username"));
    details.insert(QStringLiteral("fullName"), fullName(user));
    details.insert(QStringLiteral("nickname"), text(user, "nickname"));
    details.insert(QStringLiteral("position"), text(user, "position"));
    return details;
}

} // namespace

ChannelInfo::ChannelInfo(ApiClient *api, UserDirectory *users, QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_users(users)
{
}

bool ChannelInfo::busy() const
{
    return m_busy;
}

QString ChannelInfo::errorText() const
{
    return m_errorText;
}

QVariantMap ChannelInfo::details() const
{
    return m_details;
}

void ChannelInfo::setUserId(const QString &userId)
{
    m_userId = userId;
}

void ChannelInfo::load(const QString &channelId)
{
    clear();
    setBusy(true);
    const int request = m_request;
    m_api->get(QStringLiteral("/api/v4/channels/%1").arg(channelId),
               [this, request](const ApiResponse &response) { onChannelReply(response, request); });
}

void ChannelInfo::clear()
{
    ++m_request;
    m_details.clear();
    emit detailsChanged();
    setBusy(false);
    setErrorText(QString());
}

void ChannelInfo::onChannelReply(const ApiResponse &response, int request)
{
    if (fail(response, request))
        return;
    const QJsonObject json = response.json.object();
    merge(channelDetails(json));
    const Channel channel = Channel::fromJson(json);
    if (channel.type == QLatin1String("D"))
        fetchPartner(channel.partnerId(m_userId), request);
    else
        fetchStats(channel.id, request);
}

void ChannelInfo::fetchStats(const QString &channelId, int request)
{
    m_api->get(QStringLiteral("/api/v4/channels/%1/stats").arg(channelId),
               [this, request](const ApiResponse &response) {
                   if (fail(response, request))
                       return;
                   const int members = response.json.object()
                                           .value(QStringLiteral("member_count")).toInt();
                   merge({{QStringLiteral("memberCount"), members}});
                   setBusy(false);
               });
}

void ChannelInfo::fetchPartner(const QString &userId, int request)
{
    m_api->get(QStringLiteral("/api/v4/users/%1").arg(userId),
               [this, request](const ApiResponse &response) { onPartnerReply(response, request); });
}

void ChannelInfo::onPartnerReply(const ApiResponse &response, int request)
{
    if (fail(response, request))
        return;
    const QJsonObject user = response.json.object();
    m_users->remember(user);
    QVariantMap details = userDetails(user);
    details.insert(QStringLiteral("avatarUrl"), m_users->avatarUrl(text(user, "id")));
    merge(details);
    setBusy(false);
}

void ChannelInfo::merge(const QVariantMap &values)
{
    for (auto it = values.constBegin(); it != values.constEnd(); ++it)
        m_details.insert(it.key(), it.value());
    emit detailsChanged();
}

// True when the reply is stale or an error; an error is shown.
bool ChannelInfo::fail(const ApiResponse &response, int request)
{
    if (request != m_request)
        return true;
    if (response.ok())
        return false;
    setBusy(false);
    setErrorText(response.error.message);
    return true;
}

void ChannelInfo::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void ChannelInfo::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
