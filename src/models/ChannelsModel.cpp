// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ChannelsModel.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"
#include "sync/DraftSync.h"

#include <QJsonArray>
#include <QJsonObject>

#include <algorithm>
#include <iterator>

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

QJsonObject viewBody(const QString &channelId)
{
    QJsonObject body;
    body.insert(QStringLiteral("channel_id"), channelId);
    return body;
}

// Keeps the newest `max` read direct messages; those with a draft or unread
// messages are in Drafts and Unreads and always kept. Expects the sort order of channelLessThan.
void limitDirect(QVector<Channel> &channels, int max)
{
    const auto firstDirect = std::find_if(channels.begin(), channels.end(), [](const Channel &c) {
        return c.category() == Channel::DirectCategory;
    });
    const int keep = int(firstDirect - channels.begin()) + max;
    if (channels.size() > keep)
        channels.resize(keep);
}

// The same chat in the same section.
bool sameRow(const Channel &a, const Channel &b)
{
    return a.id == b.id && a.category() == b.category();
}

bool looksTheSame(const Channel &a, const Channel &b)
{
    return a.unreadCount == b.unreadCount && a.mentionCount == b.mentionCount
           && a.displayName == b.displayName && a.draft == b.draft;
}

} // namespace

ChannelsModel::ChannelsModel(ApiClient *api, UserDirectory *users, DraftSync *drafts,
                             QObject *parent)
    : QAbstractListModel(parent)
    , m_api(api)
    , m_users(users)
    , m_drafts(drafts)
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
    case DraftRole: return channel.draft;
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
        {DraftRole, "draft"},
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

QString ChannelsModel::filter() const
{
    return m_filter;
}

void ChannelsModel::setFilter(const QString &filter)
{
    const QString trimmed = filter.trimmed();
    if (trimmed == m_filter)
        return;
    m_filter = trimmed;
    emit filterChanged();
    setChannels(visibleChats());
}

void ChannelsModel::setUserId(const QString &userId)
{
    m_userId = userId;
}

void ChannelsModel::load(const QString &teamId)
{
    clear();
    setFilter(QString());
    m_refreshing = false;
    m_teamId = teamId;
    setBusy(true);
    const int request = ++m_request;
    m_api->get(channelsPath(teamId), [this, request](const ApiResponse &response) {
        onChannelsReply(response, request);
    });
}

// Uses the same requests as load() and the same m_request, so a load()
// started meanwhile makes the refresh's answers be ignored.
void ChannelsModel::refresh()
{
    if (m_busy || m_refreshing || m_teamId.isEmpty())
        return;
    m_refreshing = true;
    const int request = m_request;
    m_api->get(channelsPath(m_teamId), [this, request](const ApiResponse &response) {
        onChannelsReply(response, request);
    });
}

void ChannelsModel::markViewed(const QString &channelId)
{
    m_api->post(ViewPath, viewBody(channelId), [](const ApiResponse &) {});
    for (Channel &channel : m_all) {
        if (channel.id == channelId) {
            channel.unreadCount = 0;
            channel.mentionCount = 0;
        }
    }
    const int row = rowOf(channelId);
    if (row >= 0)
        clearUnread(row);
}

void ChannelsModel::reorder()
{
    m_drafts->applyTo(m_all);
    std::sort(m_all.begin(), m_all.end(), channelLessThan);
    merge(visibleChats());
}

void ChannelsModel::clear()
{
    ++m_request;
    setBusy(false);
    m_all.clear();
    setChannels(QVector<Channel>());
    setErrorText(QString());
}

void ChannelsModel::onChannelsReply(const ApiResponse &response, int request)
{
    if (request != m_request || failed(response))
        return;
    const QVector<Channel> channels = Channel::listFromJson(response.json.array());
    m_api->get(membersPath(m_teamId), [this, channels, request](const ApiResponse &members) {
        onMembersReply(members, channels, request);
    });
}

void ChannelsModel::onMembersReply(const ApiResponse &response, QVector<Channel> channels,
                                   int request)
{
    if (request != m_request || failed(response))
        return;
    channels = Channel::joinedOnly(channels, response.json.array());
    fetchDrafts(std::move(channels), request);
}

// The list is shown also when the drafts could not be fetched.
void ChannelsModel::fetchDrafts(QVector<Channel> channels, int request)
{
    m_drafts->fetch(m_teamId, [this, channels, request]() {
        if (request == m_request)
            fetchPartnerNames(channels, request);
    });
}

// Without the user names the direct messages keep their server names. All
// direct messages are named, so the search finds them by name.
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

QVector<Channel> ChannelsModel::visibleChats() const
{
    QVector<Channel> chats;
    if (m_filter.isEmpty()) {
        chats = m_all;
        limitDirect(chats, MaxDirectMessages);
        return chats;
    }
    std::copy_if(m_all.cbegin(), m_all.cend(), std::back_inserter(chats),
                 [this](const Channel &channel) { return matches(channel); });
    return chats;
}

bool ChannelsModel::matches(const Channel &channel) const
{
    return channel.displayName.contains(m_filter, Qt::CaseInsensitive)
           || (!channel.isDirect() && channel.name.contains(m_filter, Qt::CaseInsensitive));
}

QString ChannelsModel::sectionTitle(const Channel &channel) const
{
    switch (channel.category()) {
    case Channel::DraftCategory: return tr("Drafts");
    case Channel::UnreadCategory: return tr("Unreads");
    case Channel::PublicCategory: return tr("Public channels");
    case Channel::PrivateCategory: return tr("Private channels");
    case Channel::DirectCategory: return tr("Direct messages");
    }
    return QString();
}

// A failed load shows its error; a failed refresh (e.g. offline) just ends.
bool ChannelsModel::failed(const ApiResponse &response)
{
    if (response.ok())
        return false;
    if (m_refreshing) {
        m_refreshing = false;
        return true;
    }
    setBusy(false);
    setErrorText(response.error.message);
    return true;
}

void ChannelsModel::finish(QVector<Channel> channels)
{
    m_drafts->applyTo(channels);
    std::sort(channels.begin(), channels.end(), channelLessThan);
    m_all = std::move(channels);
    if (m_refreshing) {
        m_refreshing = false;
        merge(visibleChats());
        return;
    }
    setChannels(visibleChats());
    setBusy(false);
}

// The same chats in the same order: only the changed rows are updated, so
// the list does not jump. Otherwise (a chat came or went, or changed
// section) the list is replaced.
void ChannelsModel::merge(const QVector<Channel> &channels)
{
    if (!std::equal(channels.cbegin(), channels.cend(), m_channels.cbegin(), m_channels.cend(),
                    sameRow)) {
        setChannels(channels);
        return;
    }
    for (int row = 0; row < channels.size(); ++row) {
        if (looksTheSame(channels.at(row), m_channels.at(row)))
            continue;
        m_channels[row] = channels.at(row);
        emit dataChanged(index(row), index(row));
    }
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
