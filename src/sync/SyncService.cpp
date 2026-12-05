// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "SyncService.h"
#include "ServerSync.h"
#include "models/AccountsModel.h"

SyncService::SyncService(AccountsModel *accounts, QObject *parent)
    : QAbstractListModel(parent)
    , m_accounts(accounts)
{
    connect(accounts, &AccountsModel::countsChanged, this, &SyncService::followAccounts);
}

int SyncService::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_servers.size();
}

QVariant SyncService::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_servers.size())
        return QVariant();
    const ServerSync *sync = m_servers.at(index.row());
    switch (role) {
    case AccountIdRole: return sync->account().id;
    case DisplayNameRole: return sync->account().displayName();
    case UnreadRole: return sync->unreadCount();
    case MentionsRole: return sync->mentionCount();
    case ConnectedRole: return sync->connected();
    default: return QVariant();
    }
}

QHash<int, QByteArray> SyncService::roleNames() const
{
    return {{AccountIdRole, "accountId"}, {DisplayNameRole, "displayName"},
            {UnreadRole, "unread"},       {MentionsRole, "mentions"},
            {ConnectedRole, "connected"}};
}

int SyncService::totalUnread() const
{
    int total = 0;
    for (const ServerSync *sync : m_servers)
        total += sync->unreadCount();
    return total;
}

int SyncService::totalMentions() const
{
    int total = 0;
    for (const ServerSync *sync : m_servers)
        total += sync->mentionCount();
    return total;
}

ServerSync *SyncService::server(const QString &accountId) const
{
    for (ServerSync *sync : m_servers) {
        if (sync->account().id == accountId)
            return sync;
    }
    return nullptr;
}

void SyncService::setViewing(const QString &accountId, const QString &channelId)
{
    for (ServerSync *sync : m_servers)
        sync->setViewingChannel(sync->account().id == accountId ? channelId : QString());
}

void SyncService::sendTyping(const QString &accountId, const QString &channelId,
                             const QString &parentId)
{
    if (ServerSync *sync = server(accountId))
        sync->sendTyping(channelId, parentId);
}

// A server whose account logged out, or logged in again with a new token,
// gets a fresh connection.
void SyncService::followAccounts()
{
    const QList<ServerSync *> stale = staleServers();
    const QList<Account> fresh = newAccounts(stale);
    if (stale.isEmpty() && fresh.isEmpty())
        return; // e.g. only a username was saved
    beginResetModel();
    for (ServerSync *sync : stale) {
        m_servers.removeOne(sync);
        sync->deleteLater();
    }
    for (const Account &account : fresh)
        addServer(new ServerSync(account, this));
    endResetModel();
    emit countChanged();
    emit countsChanged();
}

QList<ServerSync *> SyncService::staleServers() const
{
    QList<ServerSync *> stale;
    for (ServerSync *sync : m_servers) {
        const Account now = m_accounts->find(sync->account().id);
        if (!now.loggedIn() || now.token != sync->account().token)
            stale.append(sync);
    }
    return stale;
}

// Logged-in accounts without a connection (those in stale get a new one).
QList<Account> SyncService::newAccounts(const QList<ServerSync *> &stale) const
{
    QList<Account> fresh;
    for (const Account &account : m_accounts->loggedInAccounts()) {
        ServerSync *sync = server(account.id);
        if (!sync || stale.contains(sync))
            fresh.append(account);
    }
    return fresh;
}

void SyncService::addServer(ServerSync *sync)
{
    m_servers.append(sync);
    const QString accountId = sync->account().id;
    connect(sync, &ServerSync::stateChanged, this, [this, sync]() { rowChanged(sync); });
    connect(sync, &ServerSync::countsChanged, this, [this, sync, accountId]() {
        rowChanged(sync);
        emit countsChanged();
        emit serverCountsChanged(accountId);
    });
    connect(sync, &ServerSync::eventReceived, this,
            [this, accountId](const QString &type, const QJsonObject &data) {
                emit eventReceived(accountId, type, data);
            });
    sync->start();
}

void SyncService::rowChanged(ServerSync *sync)
{
    const int row = m_servers.indexOf(sync);
    if (row >= 0)
        emit dataChanged(index(row), index(row));
}
