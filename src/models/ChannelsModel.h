// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CHANNELSMODEL_H
#define FJORDTALK_CHANNELSMODEL_H

#include "core/Channel.h"

#include <QAbstractListModel>
#include <QHash>
#include <QStringList>
#include <QVector>

class ApiClient;
class CategorySync;
class DraftSync;
class ScheduledPosts;
class UserDirectory;
struct ApiResponse;
struct ScheduledPost;

// The channels of one team the logged-in user is a member of, plus their
// direct and group messages, grouped into the sections Drafts (everything
// with an unsent message, its text in "draft"), Scheduled messages (a row for
// each, with "scheduledId" and a summary in "draft"; their chats are in the
// list as well), Unreads (everything else
// with unread messages) and then the user's categories in their order, as on
// their other devices (CategorySync): Favorites, their own, Public channels,
// Private channels and Direct messages (at most MaxDirectMessages, most
// recent). The "section" role is a key, see sectionTitle(). A collapsed
// category has one "placeholder" row, which only keeps its header in the
// list. "muted" chats count as unread only when the user is mentioned. Direct messages are named after the other
// user and carry their profile picture ("avatarUrl", empty when none) and
// their user id ("partnerId", for UserStatuses).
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
    // Counts up when the sections may have changed, for sectionCollapsed().
    Q_PROPERTY(int arrangement READ arrangement NOTIFY arrangementChanged)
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
        MutedRole,
        PlaceholderRole,
        ScheduledIdRole, // empty: the row is a chat
        PartnerIdRole,   // a direct message's other user; else empty
    };

    static constexpr int MaxDirectMessages = 10;

    ChannelsModel(ApiClient *api, UserDirectory *users, DraftSync *drafts,
                  CategorySync *categories, ScheduledPosts *scheduled,
                  QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString errorText() const;
    int arrangement() const;
    QString filter() const;
    void setFilter(const QString &filter);

    // Whose direct messages these are; needed to name them after the partner.
    void setUserId(const QString &userId);

    Q_INVOKABLE void load(const QString &teamId);
    // Tells the server the user has viewed the channel and clears its
    // unread count in the list.
    Q_INVOKABLE void markViewed(const QString &channelId);
    // When the user last read the chat before the last markViewed(), if it
    // had unread messages then; else 0. For "Summarize unread messages".
    Q_INVOKABLE qint64 unreadSince(const QString &channelId) const;
    // The user is a member of the chat (in this team, or a direct message).
    Q_INVOKABLE bool hasChannel(const QString &channelId) const;
    // A public or private channel the user may leave: not the team's
    // default channel (town-square), which every member stays in.
    Q_INVOKABLE bool leavable(const QString &channelId) const;
    // The user's direct message with someone, when they have one; else empty.
    Q_INVOKABLE QString directChannelWith(const QString &userId) const;
    // The other user of a direct message the user has; else empty.
    Q_INVOKABLE QString partnerOf(const QString &channelId) const;
    // Moves viewed chats out of Unreads, and chats in and out of Drafts. Call it when the list is shown
    // again, not while a row is being tapped (it resets the model).
    Q_INVOKABLE void reorder();
    // The section's heading, whether its header can be tapped, and whether it
    // is collapsed. While searching nothing is collapsed.
    Q_INVOKABLE QString sectionTitle(const QString &section) const;
    Q_INVOKABLE bool sectionCollapsible(const QString &section) const;
    Q_INVOKABLE bool sectionCollapsed(const QString &section) const;
    // Collapses or opens it, on all devices. Not at once, since it changes
    // the header that was tapped.
    Q_INVOKABLE void toggleSection(const QString &section);
    // Saved on the server; taken back when that fails (changeFailed).
    Q_INVOKABLE void setMuted(const QString &channelId, bool muted);
    // Fetches the team's chats again in the background and updates the list
    // in place: unread and mention counts, names, drafts; a new chat (or one that
    // left the list) rebuilds it. No busy state, no error shown - it is
    // called every few seconds while the list is on screen.
    Q_INVOKABLE void refresh();

public slots:
    void clear();
    // Something changed on the server just now: an answer to a refresh()
    // under way is too old.
    void refreshAgain();

signals:
    void busyChanged();
    void errorTextChanged();
    void countChanged();
    void filterChanged();
    void arrangementChanged();
    void changeFailed(const QString &message);

private:
    void onChannelsReply(const ApiResponse &response, int request);
    void onMembersReply(const ApiResponse &response, QVector<Channel> channels, int request);
    void fetchExtras(const QVector<Channel> &channels, int request);
    void noteArrangement();
    void showMuted(const QString &channelId, bool muted);
    const Channel *chatIn(const QString &section) const;
    void arrange(QVector<Channel> &channels) const;
    void replaceRows(const QVector<Channel> &channels);
    void fetchPartnerNames(QVector<Channel> channels, int request);
    QStringList partnerIds(const QVector<Channel> &channels) const;
    void applyPartnerNames(QVector<Channel> &channels) const;
    int rowOf(const QString &channelId) const;
    void clearUnread(int row);
    void noteUnread(const Channel &channel);
    // What the list shows of m_all: the latest direct messages, or the
    // chats matching the filter.
    QVector<Channel> visibleChats() const;
    bool matches(const Channel &channel) const;
    void addScheduled(QVector<Channel> &rows) const;
    Channel scheduledRow(const ScheduledPost &post) const;
    void finish(QVector<Channel> channels);
    void merge(const QVector<Channel> &channels);
    bool failed(const ApiResponse &response);
    void setChannels(QVector<Channel> channels);
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    UserDirectory *m_users;
    DraftSync *m_drafts;
    CategorySync *m_categories;
    ScheduledPosts *m_scheduled;
    QVector<Channel> m_all;      // every chat of the team, sorted
    QHash<QString, qint64> m_unreadSince; // see unreadSince()
    QVector<Channel> m_channels; // the rows shown
    QString m_filter;
    QString m_teamId;
    QString m_userId;
    QString m_errorText;
    int m_request = 0; // replies to an older load() are ignored
    int m_arrangement = 0;
    bool m_busy = false;
    bool m_refreshing = false; // a refresh() is under way
};

#endif // FJORDTALK_CHANNELSMODEL_H
