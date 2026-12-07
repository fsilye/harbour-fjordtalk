// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CHANNELSMODEL_H
#define FJORDTALK_CHANNELSMODEL_H

#include "core/Channel.h"

#include <QAbstractListModel>
#include <QStringList>
#include <QVector>

class ApiClient;
class DraftSync;
class UserDirectory;
struct ApiResponse;

// The channels of one team the logged-in user is a member of, plus their
// direct and group messages, grouped into the sections Drafts (everything
// with an unsent message, its text in "draft"), Unreads (everything else
// with unread messages), Public channels, Private channels and Direct
// messages (the "section" role; at most MaxDirectMessages, most recent). Direct messages are named after the other
// user and carry their profile picture ("avatarUrl", empty when none).
// "unreadCount" and "mentionCount" come from the user's channel memberships.
//
// "filter" searches the chats: while set, the list holds every chat whose
// name contains it (case does not matter), all direct messages included,
// not only the latest MaxDirectMessages.
class ChannelsModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        DisplayNameRole,
        TypeRole,
        SectionRole,
        AvatarUrlRole,
        UnreadCountRole,
        MentionCountRole,
        DraftRole,
    };

    static constexpr int MaxDirectMessages = 10;

    ChannelsModel(ApiClient *api, UserDirectory *users, DraftSync *drafts,
                  QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString errorText() const;
    QString filter() const;
    void setFilter(const QString &filter);

    // Whose direct messages these are; needed to name them after the partner.
    void setUserId(const QString &userId);

    Q_INVOKABLE void load(const QString &teamId);
    // Tells the server the user has viewed the channel and clears its
    // unread count in the list.
    Q_INVOKABLE void markViewed(const QString &channelId);
    // Moves viewed chats out of Unreads, and chats in and out of Drafts. Call it when the list is shown
    // again, not while a row is being tapped (it resets the model).
    Q_INVOKABLE void reorder();
    // Fetches the team's chats again in the background and updates the list
    // in place: unread and mention counts, names, drafts; a new chat (or one that
    // left the list) rebuilds it. No busy state, no error shown - it is
    // called every few seconds while the list is on screen.
    Q_INVOKABLE void refresh();

public slots:
    void clear();

signals:
    void busyChanged();
    void errorTextChanged();
    void countChanged();
    void filterChanged();

private:
    void onChannelsReply(const ApiResponse &response, int request);
    void onMembersReply(const ApiResponse &response, QVector<Channel> channels, int request);
    void fetchDrafts(QVector<Channel> channels, int request);
    void fetchPartnerNames(QVector<Channel> channels, int request);
    QStringList partnerIds(const QVector<Channel> &channels) const;
    void applyPartnerNames(QVector<Channel> &channels) const;
    QString sectionTitle(const Channel &channel) const;
    int rowOf(const QString &channelId) const;
    void clearUnread(int row);
    // What the list shows of m_all: the latest direct messages, or the
    // chats matching the filter.
    QVector<Channel> visibleChats() const;
    bool matches(const Channel &channel) const;
    void finish(QVector<Channel> channels);
    void merge(const QVector<Channel> &channels);
    bool failed(const ApiResponse &response);
    void setChannels(QVector<Channel> channels);
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    UserDirectory *m_users;
    DraftSync *m_drafts;
    QVector<Channel> m_all;      // every chat of the team, sorted
    QVector<Channel> m_channels; // the rows shown
    QString m_filter;
    QString m_teamId;
    QString m_userId;
    QString m_errorText;
    int m_request = 0; // replies to an older load() are ignored
    bool m_busy = false;
    bool m_refreshing = false; // a refresh() is under way
};

#endif // FJORDTALK_CHANNELSMODEL_H
