// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "UnifiedUnreadsModel.h"
#include "AccountsModel.h"
#include "network/ApiClient.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QStringList>
#include <QTimer>

#include <algorithm>
#include <iterator>

namespace {

const QString TeamsPath = QStringLiteral("/api/v4/users/me/teams");
const QString UsersByIdsPath = QStringLiteral("/api/v4/users/ids");

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

QVector<Channel> unreadOnly(const QVector<Channel> &channels)
{
    QVector<Channel> unread;
    std::copy_if(channels.cbegin(), channels.cend(), std::back_inserter(unread),
                 [](const Channel &channel) { return channel.unreadCount > 0; });
    return unread;
}

QStringList partnerIds(const QVector<Channel> &channels, const QString &ownUserId)
{
    QStringList ids;
    for (const Channel &channel : channels)
        ids.append(channel.partnerId(ownUserId));
    ids.removeAll(QString());
    ids.removeDuplicates();
    return ids;
}

void applyNames(QVector<Channel> &channels, const QJsonArray &users, const QString &ownUserId)
{
    QHash<QString, QString> names;
    for (const QJsonValue &value : users)
        names.insert(text(value.toObject(), "id"), text(value.toObject(), "username"));
    for (Channel &channel : channels) {
        const QString name = names.value(channel.partnerId(ownUserId));
        if (!name.isEmpty())
            channel.displayName = name;
    }
}

} // namespace

UnifiedUnreadsModel::UnifiedUnreadsModel(AccountsModel *accounts, QObject *parent)
    : QAbstractListModel(parent)
    , m_accounts(accounts)
{
}

int UnifiedUnreadsModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

QVariant UnifiedUnreadsModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_entries.size())
        return QVariant();
    const Entry &entry = m_entries.at(index.row());
    switch (role) {
    case AccountIdRole: return entry.accountId;
    case ChannelIdRole: return entry.channel.id;
    case DisplayNameRole: return entry.channel.displayName;
    case TypeRole: return entry.channel.type;
    case SectionRole: return sectionTitle(entry.channel);
    case PlaceRole: return entry.place;
    case UnreadCountRole: return entry.channel.unreadCount;
    case MentionCountRole: return entry.channel.mentionCount;
    default: return QVariant();
    }
}

QHash<int, QByteArray> UnifiedUnreadsModel::roleNames() const
{
    return {
        {AccountIdRole, "accountId"},
        {ChannelIdRole, "channelId"},
        {DisplayNameRole, "displayName"},
        {TypeRole, "type"},
        {SectionRole, "section"},
        {PlaceRole, "place"},
        {UnreadCountRole, "unreadCount"},
        {MentionCountRole, "mentionCount"},
    };
}

bool UnifiedUnreadsModel::busy() const
{
    return m_pending > 0;
}

void UnifiedUnreadsModel::reload()
{
    clear();
    for (const Account &account : m_accounts->loggedInAccounts())
        fetchTeams(account, m_generation);
}

// Deferred: opening may rebuild the page stack, which must not happen
// inside the tapped row's own click handler.
void UnifiedUnreadsModel::requestOpen(const QString &accountId, const QString &channelId)
{
    QTimer::singleShot(0, this, [this, accountId, channelId]() { open(accountId, channelId); });
}

void UnifiedUnreadsModel::open(const QString &accountId, const QString &channelId)
{
    for (int row = 0; row < m_entries.size(); ++row) {
        const Entry entry = m_entries.at(row);
        if (entry.accountId != accountId || entry.channel.id != channelId)
            continue;
        beginRemoveRows(QModelIndex(), row, row);
        m_entries.removeAt(row);
        endRemoveRows();
        emit countChanged();
        emit openRequested(accountId, channelId, entry.channel.displayName, entry.channel.type);
        return;
    }
}

void UnifiedUnreadsModel::clear()
{
    ++m_generation;
    const bool wasBusy = busy();
    m_pending = 0;
    beginResetModel();
    m_entries.clear();
    endResetModel();
    emit countChanged();
    if (wasBusy)
        emit busyChanged();
}

ApiClient *UnifiedUnreadsModel::clientFor(const Account &account)
{
    ApiClient *&client = m_clients[account.id];
    if (!client)
        client = new ApiClient(this);
    client->setServer(QUrl(account.server));
    client->setToken(account.token);
    return client;
}

void UnifiedUnreadsModel::fetchTeams(const Account &account, int generation)
{
    startRequest();
    clientFor(account)->get(TeamsPath, [this, account, generation](const ApiResponse &response) {
        if (generation != m_generation)
            return;
        for (const QJsonValue &team : response.json.array())
            fetchTeam(account, team.toObject(), generation);
        finishRequest();
    });
}

void UnifiedUnreadsModel::fetchTeam(const Account &account, const QJsonObject &team,
                                    int generation)
{
    const QString teamId = text(team, "id");
    const QString place = account.displayName() + QStringLiteral(" · ")
                          + text(team, "display_name");
    const QString path = QStringLiteral("/api/v4/users/me/teams/%1/channels").arg(teamId);
    startRequest();
    clientFor(account)->get(path, [=](const ApiResponse &response) {
        if (generation != m_generation)
            return;
        if (response.ok())
            fetchMembers(account, place, teamId, Channel::listFromJson(response.json.array()),
                         generation);
        finishRequest();
    });
}

void UnifiedUnreadsModel::fetchMembers(const Account &account, const QString &place,
                                       const QString &teamId, const QVector<Channel> &channels,
                                       int generation)
{
    const QString path = QStringLiteral("/api/v4/users/me/teams/%1/channels/members").arg(teamId);
    startRequest();
    clientFor(account)->get(path, [=](const ApiResponse &response) {
        if (generation != m_generation)
            return;
        if (response.ok())
            nameDirect(account, place,
                       unreadOnly(Channel::joinedOnly(channels, response.json.array())),
                       generation);
        finishRequest();
    });
}

// Direct messages are named after the other user; without the names they
// keep the server's channel names.
void UnifiedUnreadsModel::nameDirect(const Account &account, const QString &place,
                                     QVector<Channel> unread, int generation)
{
    const QStringList ids = partnerIds(unread, account.userId);
    if (ids.isEmpty()) {
        addEntries(account.id, place, unread);
        return;
    }
    startRequest();
    clientFor(account)->post(UsersByIdsPath, QJsonArray::fromStringList(ids),
                             [=](const ApiResponse &response) mutable {
                                 if (generation != m_generation)
                                     return;
                                 applyNames(unread, response.json.array(), account.userId);
                                 addEntries(account.id, place, unread);
                                 finishRequest();
                             });
}

// Direct messages come with every team of a server; they are listed once,
// without a team name.
void UnifiedUnreadsModel::addEntries(const QString &accountId, const QString &place,
                                     const QVector<Channel> &unread)
{
    const QString server = m_accounts->find(accountId).displayName();
    beginResetModel();
    for (const Channel &channel : unread) {
        if (!contains(accountId, channel.id))
            m_entries.append({accountId, channel.isDirect() ? server : place, channel});
    }
    std::sort(m_entries.begin(), m_entries.end(), [](const Entry &a, const Entry &b) {
        if (a.channel.kind() != b.channel.kind())
            return a.channel.kind() < b.channel.kind();
        return a.channel.lastPostAt > b.channel.lastPostAt;
    });
    endResetModel();
    emit countChanged();
}

bool UnifiedUnreadsModel::contains(const QString &accountId, const QString &channelId) const
{
    return std::any_of(m_entries.cbegin(), m_entries.cend(), [&](const Entry &entry) {
        return entry.accountId == accountId && entry.channel.id == channelId;
    });
}

QString UnifiedUnreadsModel::sectionTitle(const Channel &channel) const
{
    switch (channel.kind()) {
    case Channel::PrivateCategory: return tr("Private channels");
    case Channel::DirectCategory: return tr("Direct messages");
    default: return tr("Public channels");
    }
}

void UnifiedUnreadsModel::startRequest()
{
    if (m_pending++ == 0)
        emit busyChanged();
}

void UnifiedUnreadsModel::finishRequest()
{
    if (m_pending > 0 && --m_pending == 0)
        emit busyChanged();
}
