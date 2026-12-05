// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_SYNCSERVICE_H
#define FJORDTALK_SYNCSERVICE_H

#include "auth/Account.h"

#include <QAbstractListModel>
#include <QHash>
#include <QJsonObject>
#include <QList>

class AccountsModel;
class ServerSync;

// Keeps FjordTalk in step with the user's other Mattermost apps, live, on
// every server they are logged in to: one ServerSync (Mattermost's
// WebSocket event stream) per logged-in account, started and stopped as
// accounts log in and out. As a list model it gives the cover one row per
// server with its unread and mention counts and whether it is connected.
// The events go out with eventReceived(accountId, type, data); main.cpp
// passes those of the active account on to the chat and the chat list.
// Later: the user's status (online / away) and drafts. QML: "syncService".
class SyncService : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(int totalUnread READ totalUnread NOTIFY countsChanged)
    Q_PROPERTY(int totalMentions READ totalMentions NOTIFY countsChanged)

public:
    enum Roles {
        AccountIdRole = Qt::UserRole + 1,
        DisplayNameRole,
        UnreadRole,
        MentionsRole,
        ConnectedRole,
    };

    explicit SyncService(AccountsModel *accounts, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int totalUnread() const;
    int totalMentions() const;
    // The account's ServerSync, or null when it is not logged in.
    ServerSync *server(const QString &accountId) const;

    // The chat on screen (none: empty ids): its new posts are not unread.
    Q_INVOKABLE void setViewing(const QString &accountId, const QString &channelId);
    // The user is typing in this chat (parentId: the thread, or empty).
    Q_INVOKABLE void sendTyping(const QString &accountId, const QString &channelId,
                                const QString &parentId);

public slots:
    // Starts and stops connections to match the logged-in accounts.
    void followAccounts();

signals:
    void countChanged();
    void countsChanged();
    void serverCountsChanged(const QString &accountId);
    void eventReceived(const QString &accountId, const QString &type, const QJsonObject &data);

private:
    QList<ServerSync *> staleServers() const;
    QList<Account> newAccounts(const QList<ServerSync *> &stale) const;
    void addServer(ServerSync *sync);
    void rowChanged(ServerSync *sync);

    AccountsModel *m_accounts;
    QList<ServerSync *> m_servers;
};

#endif // FJORDTALK_SYNCSERVICE_H
