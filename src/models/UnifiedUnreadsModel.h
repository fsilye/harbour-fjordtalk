// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_UNIFIEDUNREADSMODEL_H
#define FJORDTALK_UNIFIEDUNREADSMODEL_H

#include "auth/Account.h"
#include "core/Channel.h"
#include "network/AccountClients.h"

#include <QAbstractListModel>
#include <QHash>
#include <QVector>

class AccountsModel;
struct ApiResponse;

// Every channel and direct message with unread messages on every server
// the user is logged in to, in the sections Public channels, Private
// channels and Direct messages ("section"), most recent first. Each server
// is asked with an ApiClient of its own, so the active account is not
// disturbed: /users/me/teams, then per team its channels and the user's
// channel members (unread counts), and /users/ids for direct-message names.
// QML: "unifiedUnreads".
class UnifiedUnreadsModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    // All unread messages in the listed chats together (for the cover).
    Q_PROPERTY(int unreadMessages READ unreadMessages NOTIFY countChanged)

public:
    enum Roles {
        AccountIdRole = Qt::UserRole + 1,
        ChannelIdRole,
        DisplayNameRole,
        TypeRole,
        SectionRole,
        PlaceRole,
        UnreadCountRole,
        MentionCountRole,
    };

    explicit UnifiedUnreadsModel(AccountsModel *accounts, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    int unreadMessages() const;

    Q_INVOKABLE void reload();
    // Takes the chat off the list and asks the app to open it
    // (openRequested), switching to its server when needed.
    Q_INVOKABLE void requestOpen(const QString &accountId, const QString &channelId);

public slots:
    void clear();

signals:
    void busyChanged();
    void countChanged();
    void openRequested(const QString &accountId, const QString &channelId,
                       const QString &name, const QString &type);

private:
    struct Entry
    {
        QString accountId;
        QString place; // "Server · Team"
        Channel channel;
    };

    void open(const QString &accountId, const QString &channelId);
    void fetchTeams(const Account &account, int generation);
    void fetchTeam(const Account &account, const QJsonObject &team, int generation);
    void fetchMembers(const Account &account, const QString &place, const QString &teamId,
                      const QVector<Channel> &channels, int generation);
    void nameDirect(const Account &account, const QString &place, QVector<Channel> unread,
                    int generation);
    void addEntries(const QString &accountId, const QString &place,
                    const QVector<Channel> &unread);
    bool contains(const QString &accountId, const QString &channelId) const;
    QString sectionTitle(const Channel &channel) const;
    void startRequest();
    void finishRequest();

    AccountsModel *m_accounts;
    AccountClients m_clients;
    QVector<Entry> m_entries;
    int m_generation = 0; // replies from an earlier reload() are ignored
    int m_pending = 0;
};

#endif // FJORDTALK_UNIFIEDUNREADSMODEL_H
