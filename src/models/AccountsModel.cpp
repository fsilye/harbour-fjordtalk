// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "AccountsModel.h"

#include <algorithm>
#include <iterator>

AccountsModel::AccountsModel(QObject *parent)
    : QAbstractListModel(parent)
    , m_accounts(m_store.accounts())
    , m_activeId(m_store.activeId())
{
}

int AccountsModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_accounts.size();
}

QVariant AccountsModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_accounts.size())
        return QVariant();
    const Account &account = m_accounts.at(index.row());
    switch (role) {
    case IdRole: return account.id;
    case ServerRole: return account.server;
    case DisplayNameRole: return account.displayName();
    case UsernameRole: return account.username;
    case LoggedInRole: return account.loggedIn();
    case ActiveRole: return account.id == m_activeId;
    default: return QVariant();
    }
}

QHash<int, QByteArray> AccountsModel::roleNames() const
{
    return {
        {IdRole, "accountId"},
        {ServerRole, "server"},
        {DisplayNameRole, "displayName"},
        {UsernameRole, "username"},
        {LoggedInRole, "loggedIn"},
        {ActiveRole, "active"},
    };
}

int AccountsModel::loggedInCount() const
{
    return int(std::count_if(m_accounts.cbegin(), m_accounts.cend(),
                             [](const Account &account) { return account.loggedIn(); }));
}

QList<Account> AccountsModel::loggedInAccounts() const
{
    QList<Account> loggedIn;
    std::copy_if(m_accounts.cbegin(), m_accounts.cend(), std::back_inserter(loggedIn),
                 [](const Account &account) { return account.loggedIn(); });
    return loggedIn;
}

Account AccountsModel::find(const QString &id) const
{
    const int row = rowOf(id);
    return row < 0 ? Account() : m_accounts.at(row);
}

Account AccountsModel::forServer(const QString &server) const
{
    for (const Account &account : m_accounts) {
        if (account.server == server)
            return account;
    }
    return Account();
}

Account AccountsModel::firstLoggedIn(const QString &exceptId) const
{
    for (const Account &account : m_accounts) {
        if (account.loggedIn() && account.id != exceptId)
            return account;
    }
    return Account();
}

QString AccountsModel::activeId() const
{
    return m_activeId;
}

void AccountsModel::upsert(const Account &account)
{
    const int row = rowOf(account.id);
    if (row >= 0) {
        m_accounts[row] = account;
        rowsChanged(row, row);
    } else {
        beginInsertRows(QModelIndex(), m_accounts.size(), m_accounts.size());
        m_accounts.append(account);
        endInsertRows();
    }
    save();
}

void AccountsModel::setActive(const QString &id)
{
    if (m_activeId == id)
        return;
    m_activeId = id;
    m_store.saveActiveId(id);
    rowsChanged(0, m_accounts.size() - 1);
    emit activeChanged();
}

void AccountsModel::forgetToken(const QString &id)
{
    Account account = find(id);
    if (!account.isValid())
        return;
    account.token.clear();
    upsert(account);
}

void AccountsModel::remove(const QString &id)
{
    const int row = rowOf(id);
    if (row < 0 || m_accounts.at(row).loggedIn())
        return;
    beginRemoveRows(QModelIndex(), row, row);
    m_accounts.removeAt(row);
    endRemoveRows();
    save();
}

int AccountsModel::rowOf(const QString &id) const
{
    for (int row = 0; row < m_accounts.size(); ++row) {
        if (m_accounts.at(row).id == id)
            return row;
    }
    return -1;
}

void AccountsModel::save()
{
    m_store.saveAccounts(m_accounts);
    emit countsChanged();
}

void AccountsModel::rowsChanged(int first, int last)
{
    if (first <= last)
        emit dataChanged(index(first), index(last));
}
