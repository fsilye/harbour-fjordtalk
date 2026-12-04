// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_ACCOUNTSMODEL_H
#define FJORDTALK_ACCOUNTSMODEL_H

#include "auth/Account.h"
#include "auth/AccountStore.h"

#include <QAbstractListModel>
#include <QList>

// All saved servers (accounts), logged in or not, and which one is active.
// Every change is saved at once (AccountStore). QML sees it as "accounts";
// main.cpp also offers two filtered views of it: "loggedInServers" (the
// server picker) and "savedServers" (quick login on the login page).
class AccountsModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countsChanged)
    Q_PROPERTY(int loggedInCount READ loggedInCount NOTIFY countsChanged)
    Q_PROPERTY(QString activeId READ activeId NOTIFY activeChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        ServerRole,
        DisplayNameRole,
        UsernameRole,
        LoggedInRole,
        ActiveRole,
    };

    explicit AccountsModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int loggedInCount() const;
    QList<Account> loggedInAccounts() const;
    Account find(const QString &id) const;
    Account forServer(const QString &server) const;
    // The first logged-in account other than exceptId, or an invalid one.
    Account firstLoggedIn(const QString &exceptId = QString()) const;
    QString activeId() const;

    void upsert(const Account &account);
    void setActive(const QString &id);
    void forgetToken(const QString &id);
    // Forgets a saved server; only for servers the user is logged out of.
    Q_INVOKABLE void remove(const QString &id);

signals:
    void countsChanged();
    void activeChanged();

private:
    int rowOf(const QString &id) const;
    void save();
    void rowsChanged(int first, int last);

    AccountStore m_store;
    QList<Account> m_accounts;
    QString m_activeId;
};

#endif // FJORDTALK_ACCOUNTSMODEL_H
