// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ChannelsModel.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QHash>

#include <algorithm>

namespace {

QString channelsPath(const QString &teamId)
{
    return QStringLiteral("/api/v4/users/me/teams/%1/channels").arg(teamId);
}

QString membersPath(const QString &teamId)
{
    return QStringLiteral("/api/v4/users/me/teams/%1/channels/members").arg(teamId);
}

const QString ViewPath = QStringLiteral("/api/v4/channels/members/me/view");

QHash<QString, QJsonObject> membersByChannel(const QJsonArray &members)
{
    QHash<QString, QJsonObject> byChannel;
    for (const QJsonValue &value : members) {
        const QJsonObject member = value.toObject();
        byChannel.insert(member.value(QStringLiteral("channel_id")).toString(), member);
    }
    return byChannel;
}

// Direct messages are always the user's own; other channels must be joined.
// Kept channels get their unread counts from the membership.
QVector<Channel> joinedOnly(const QVector<Channel> &channels,
                            const QHash<QString, QJsonObject> &members)
{
    QVector<Channel> kept;
    for (Channel channel : channels) {
        const auto member = members.constFind(channel.id);
        if (member != members.constEnd())
            channel.applyMembership(member.value());
        if (channel.isDirect() || member != members.constEnd())
            kept.append(channel);
    }
    return kept;
}

QJsonObject viewBody(const QString &channelId)
{
    QJsonObject body;
    body.insert(QStringLiteral("channel_id"), channelId);
    return body;
}

// Keeps the newest `max` read direct messages; unread ones are in Unreads
// and always kept. Expects the sort order of channelLessThan.
void limitDirect(QVector<Channel> &channels, int max)
{
    const auto firstDirect = std::find_if(channels.begin(), channels.end(), [](const Channel &c) {
        return c.category() == Channel::DirectCategory;
    });
    const int keep = int(firstDirect - channels.begin()) + max;
    if (channels.size() > keep)
        channels.resize(keep);
}

QVector<Channel> channelsFromJson(const QJsonArray &array)
{
    QVector<Channel> channels;
    channels.reserve(array.size());
    for (const QJsonValue &value : array) {
        const Channel channel = Channel::fromJson(value.toObject());
        if (!channel.deleted)
            channels.append(channel);
    }
    return channels;
}

} // namespace

ChannelsModel::ChannelsModel(ApiClient *api, UserDirectory *users, QObject *parent)
    : QAbstractListModel(parent)
    , m_api(api)
    , m_users(users)
{
}

int ChannelsModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_channels.size();
}

QVariant ChannelsModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_channels.size())
        return QVariant();
    const Channel &channel = m_channels.at(index.row());
    switch (role) {
    case IdRole: return channel.id;
    case DisplayNameRole: return channel.displayName;
    case TypeRole: return channel.type;
    case SectionRole: return sectionTitle(channel);
    case AvatarUrlRole: return m_users->avatarUrl(channel.partnerId(m_userId));
    case UnreadCountRole: return channel.unreadCount;
    case MentionCountRole: return channel.mentionCount;
    default: return QVariant();
    }
}

QHash<int, QByteArray> ChannelsModel::roleNames() const
{
    return {
        {IdRole, "channelId"},
        {DisplayNameRole, "displayName"},
        {TypeRole, "type"},
        {SectionRole, "section"},
        {AvatarUrlRole, "avatarUrl"},
        {UnreadCountRole, "unreadCount"},
        {MentionCountRole, "mentionCount"},
    };
}

bool ChannelsModel::busy() const
{
    return m_busy;
}

QString ChannelsModel::errorText() const
{
    return m_errorText;
}

void ChannelsModel::setUserId(const QString &userId)
{
    m_userId = userId;
}

void ChannelsModel::load(const QString &teamId)
{
    clear();
    m_teamId = teamId;
    setBusy(true);
    const int request = ++m_request;
    m_api->get(channelsPath(teamId), [this, request](const ApiResponse &response) {
        onChannelsReply(response, request);
    });
}

void ChannelsModel::markViewed(const QString &channelId)
{
    m_api->post(ViewPath, viewBody(channelId), [](const ApiResponse &) {});
    const int row = rowOf(channelId);
    if (row >= 0)
        clearUnread(row);
}

void ChannelsModel::reorder()
{
    if (std::is_sorted(m_channels.cbegin(), m_channels.cend(), channelLessThan))
        return;
    beginResetModel();
    std::sort(m_channels.begin(), m_channels.end(), channelLessThan);
    limitDirect(m_channels, MaxDirectMessages);
    endResetModel();
    emit countChanged();
}

void ChannelsModel::clear()
{
    ++m_request;
    setBusy(false);
    setChannels(QVector<Channel>());
    setErrorText(QString());
}

void ChannelsModel::onChannelsReply(const ApiResponse &response, int request)
{
    if (request != m_request)
        return;
    if (!response.ok()) {
        setBusy(false);
        setErrorText(response.error.message);
        return;
    }
    const QVector<Channel> channels = channelsFromJson(response.json.array());
    m_api->get(membersPath(m_teamId), [this, channels, request](const ApiResponse &members) {
        onMembersReply(members, channels, request);
    });
}

void ChannelsModel::onMembersReply(const ApiResponse &response, QVector<Channel> channels,
                                   int request)
{
    if (request != m_request)
        return;
    if (!response.ok()) {
        setBusy(false);
        setErrorText(response.error.message);
        return;
    }
    channels = joinedOnly(channels, membersByChannel(response.json.array()));
    std::sort(channels.begin(), channels.end(), channelLessThan);
    limitDirect(channels, MaxDirectMessages);
    fetchPartnerNames(std::move(channels), request);
}

// Without the user names the direct messages keep their server names.
void ChannelsModel::fetchPartnerNames(QVector<Channel> channels, int request)
{
    m_users->resolve(partnerIds(channels), [this, channels, request]() mutable {
        if (request != m_request)
            return;
        applyPartnerNames(channels);
        finish(std::move(channels));
    });
}

QStringList ChannelsModel::partnerIds(const QVector<Channel> &channels) const
{
    QStringList ids;
    for (const Channel &channel : channels)
        ids.append(channel.partnerId(m_userId));
    return ids;
}

void ChannelsModel::applyPartnerNames(QVector<Channel> &channels) const
{
    for (Channel &channel : channels) {
        const QString name = m_users->username(channel.partnerId(m_userId));
        if (!name.isEmpty())
            channel.displayName = name;
    }
}

int ChannelsModel::rowOf(const QString &channelId) const
{
    for (int row = 0; row < m_channels.size(); ++row) {
        if (m_channels.at(row).id == channelId)
            return row;
    }
    return -1;
}

void ChannelsModel::clearUnread(int row)
{
    m_channels[row].unreadCount = 0;
    m_channels[row].mentionCount = 0;
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed, {UnreadCountRole, MentionCountRole});
}

QString ChannelsModel::sectionTitle(const Channel &channel) const
{
    switch (channel.category()) {
    case Channel::UnreadCategory: return tr("Unreads");
    case Channel::PublicCategory: return tr("Public channels");
    case Channel::PrivateCategory: return tr("Private channels");
    case Channel::DirectCategory: return tr("Direct messages");
    }
    return QString();
}

void ChannelsModel::finish(QVector<Channel> channels)
{
    std::sort(channels.begin(), channels.end(), channelLessThan);
    setChannels(std::move(channels));
    setBusy(false);
}

void ChannelsModel::setChannels(QVector<Channel> channels)
{
    beginResetModel();
    m_channels = std::move(channels);
    endResetModel();
    emit countChanged();
}

void ChannelsModel::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void ChannelsModel::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
