// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CHANNELSMODEL_H
#define FJORDTALK_CHANNELSMODEL_H

#include "core/Channel.h"

#include <QAbstractListModel>
#include <QStringList>
#include <QVector>

class ApiClient;
class UserDirectory;
struct ApiResponse;

// The channels of one team the logged-in user is a member of, plus their
// direct and group messages, grouped into the sections Unreads (everything
// with unread messages), Public channels, Private channels and Direct
// messages (the "section" role; at most MaxDirectMessages, most recent). Direct messages are named after the other
// user and carry their profile picture ("avatarUrl", empty when none).
// "unreadCount" and "mentionCount" come from the user's channel memberships.
class ChannelsModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        DisplayNameRole,
        TypeRole,
        SectionRole,
        AvatarUrlRole,
        UnreadCountRole,
        MentionCountRole,
    };

    static constexpr int MaxDirectMessages = 10;

    ChannelsModel(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString errorText() const;

    // Whose direct messages these are; needed to name them after the partner.
    void setUserId(const QString &userId);

    Q_INVOKABLE void load(const QString &teamId);
    // Tells the server the user has viewed the channel and clears its
    // unread count in the list.
    Q_INVOKABLE void markViewed(const QString &channelId);
    // Moves viewed chats out of Unreads. Call it when the list is shown
    // again, not while a row is being tapped (it resets the model).
    Q_INVOKABLE void reorder();
    // Fetches the team's chats again in the background and updates the list
    // in place: unread and mention counts, names; a new chat (or one that
    // left the list) rebuilds it. No busy state, no error shown - it is
    // called every few seconds while the list is on screen.
    Q_INVOKABLE void refresh();

public slots:
    void clear();

signals:
    void busyChanged();
    void errorTextChanged();
    void countChanged();

private:
    void onChannelsReply(const ApiResponse &response, int request);
    void onMembersReply(const ApiResponse &response, QVector<Channel> channels, int request);
    void fetchPartnerNames(QVector<Channel> channels, int request);
    QStringList partnerIds(const QVector<Channel> &channels) const;
    void applyPartnerNames(QVector<Channel> &channels) const;
    QString sectionTitle(const Channel &channel) const;
    int rowOf(const QString &channelId) const;
    void clearUnread(int row);
    void finish(QVector<Channel> channels);
    void merge(const QVector<Channel> &channels);
    bool failed(const ApiResponse &response);
    void setChannels(QVector<Channel> channels);
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    UserDirectory *m_users;
    QVector<Channel> m_channels;
    QString m_teamId;
    QString m_userId;
    QString m_errorText;
    int m_request = 0; // replies to an older load() are ignored
    bool m_busy = false;
    bool m_refreshing = false; // a refresh() is under way
};

#endif // FJORDTALK_CHANNELSMODEL_H
