// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ChannelsModel.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QJsonArray>
#include <QJsonObject>

#include <algorithm>

namespace {

QString channelsPath(const QString &teamId)
{
    return QStringLiteral("/api/v4/users/me/teams/%1/channels").arg(teamId);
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
    setBusy(true);
    const int request = ++m_request;
    m_api->get(channelsPath(teamId), [this, request](const ApiResponse &response) {
        onChannelsReply(response, request);
    });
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
    fetchPartnerNames(channelsFromJson(response.json.array()), request);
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

QString ChannelsModel::sectionTitle(const Channel &channel) const
{
    switch (channel.category()) {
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
