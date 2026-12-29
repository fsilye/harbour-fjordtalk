// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ChannelsModel.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"
#include "sync/CategorySync.h"
#include "sync/DraftSync.h"
#include "sync/ScheduledPosts.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
#include <QTimer>

#include <algorithm>
#include <iterator>
#include <memory>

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

QString notifyPath(const QString &channelId)
{
    return QStringLiteral("/api/v4/channels/%1/members/me/notify_props").arg(channelId);
}

// The server keeps the settings that are not named.
QJsonObject mutedBody(bool muted)
{
    return {{QStringLiteral("mark_unread"),
             muted ? QStringLiteral("mention") : QStringLiteral("all")}};
}

bool inDirectSection(const Channel &channel)
{
    return channel.category() == Channel::DirectCategory && !channel.ownSection;
}

// Keeps the `max` most recent of the section Direct messages, however it is
// sorted; those in other sections are always kept.
void limitDirect(QVector<Channel> &channels, int max)
{
    QVector<qint64> times;
    for (const Channel &channel : channels) {
        if (inDirectSection(channel))
            times.append(channel.lastPostAt);
    }
    if (times.size() <= max)
        return;
    std::sort(times.begin(), times.end(), std::greater<qint64>());
    const qint64 oldest = times.at(max - 1);
    int kept = 0;
    channels.erase(std::remove_if(channels.begin(), channels.end(),
                                  [oldest, max, &kept](const Channel &channel) {
                                      return inDirectSection(channel)
                                             && (channel.lastPostAt < oldest || ++kept > max);
                                  }),
                   channels.end());
}

void rememberSections(QVector<Channel> &channels)
{
    for (Channel &channel : channels)
        channel.shownIn = channel.section();
}

bool inCollapsed(const Channel &channel)
{
    return channel.collapsed && channel.category() >= Channel::PublicCategory;
}

// Leaves one placeholder of each collapsed section. Expects the sections in
// order.
QVector<Channel> collapse(const QVector<Channel> &channels)
{
    QVector<Channel> rows;
    for (Channel channel : channels) {
        channel.placeholder = inCollapsed(channel);
        if (!channel.placeholder || rows.isEmpty() || rows.last().shownIn != channel.shownIn)
            rows.append(channel);
    }
    return rows;
}

// The same chat, or scheduled message, in the same section.
bool sameRow(const Channel &a, const Channel &b)
{
    return a.id == b.id && a.shownIn == b.shownIn && a.placeholder == b.placeholder
           && a.scheduledId == b.scheduledId;
}

bool looksTheSame(const Channel &a, const Channel &b)
{
    return a.unreadCount == b.unreadCount && a.mentionCount == b.mentionCount
           && a.displayName == b.displayName && a.draft == b.draft
           && a.muted == b.muted && a.categoryId == b.categoryId;
}

} // namespace

ChannelsModel::ChannelsModel(ApiClient *api, UserDirectory *users, DraftSync *drafts,
                             CategorySync *categories, ScheduledPosts *scheduled,
                             QObject *parent)
    : QAbstractListModel(parent)
    , m_api(api)
    , m_users(users)
    , m_drafts(drafts)
    , m_categories(categories)
    , m_scheduled(scheduled)
{
    connect(categories, &CategorySync::changed, this, &ChannelsModel::reorder);
    connect(scheduled, &ScheduledPosts::changed, this, &ChannelsModel::reorder);
    connect(categories, &CategorySync::failed, this, &ChannelsModel::changeFailed);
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
    case SectionRole: return channel.shownIn;
    case AvatarUrlRole: return m_users->avatarUrl(channel.partnerId(m_userId));
    case UnreadCountRole: return channel.unreadCount;
    case MentionCountRole: return channel.mentionCount;
    case DraftRole: return channel.draft;
    case MutedRole: return channel.muted;
    case PlaceholderRole: return channel.placeholder;
    case ScheduledIdRole: return channel.scheduledId;
    case PartnerIdRole: return channel.partnerId(m_userId);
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
        {MutedRole, "muted"},
        {PlaceholderRole, "placeholder"},
        {ScheduledIdRole, "scheduledId"},
        {PartnerIdRole, "partnerId"},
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

int ChannelsModel::arrangement() const
{
    return m_arrangement;
}

void ChannelsModel::noteArrangement()
{
    ++m_arrangement;
    emit arrangementChanged();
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

void ChannelsModel::refreshAgain()
{
    if (m_busy)
        return;
    ++m_request;
    m_refreshing = false;
    refresh();
}

void ChannelsModel::markViewed(const QString &channelId)
{
    m_api->post(ViewPath, viewBody(channelId), [](const ApiResponse &) {});
    for (Channel &channel : m_all) {
        if (channel.id == channelId) {
            noteUnread(channel);
            channel.unreadCount = 0;
            channel.mentionCount = 0;
            channel.viewedAt = QDateTime::currentMSecsSinceEpoch();
        }
    }
    const int row = rowOf(channelId);
    if (row >= 0)
        clearUnread(row);
}

void ChannelsModel::noteUnread(const Channel &channel)
{
    if (channel.unreadCount > 0 && channel.viewedAt > 0)
        m_unreadSince.insert(channel.id, channel.viewedAt);
    else
        m_unreadSince.remove(channel.id);
}

qint64 ChannelsModel::unreadSince(const QString &channelId) const
{
    return m_unreadSince.value(channelId);
}

bool ChannelsModel::hasChannel(const QString &channelId) const
{
    return std::any_of(m_all.cbegin(), m_all.cend(),
                       [&channelId](const Channel &channel) { return channel.id == channelId; });
}

bool ChannelsModel::leavable(const QString &channelId) const
{
    const auto it = std::find_if(m_all.cbegin(), m_all.cend(),
                                 [&channelId](const Channel &channel) { return channel.id == channelId; });
    return it != m_all.cend() && (it->type == QLatin1String("O") || it->type == QLatin1String("P"))
           && it->name != QLatin1String("town-square");
}

QString ChannelsModel::directChannelWith(const QString &userId) const
{
    const auto it = std::find_if(m_all.cbegin(), m_all.cend(), [this, &userId](const Channel &c) {
        return c.type == QLatin1String("D") && c.partnerId(m_userId) == userId;
    });
    return it == m_all.cend() ? QString() : it->id;
}

QString ChannelsModel::partnerOf(const QString &channelId) const
{
    const auto it = std::find_if(m_all.cbegin(), m_all.cend(),
                                 [&channelId](const Channel &channel) { return channel.id == channelId; });
    return it == m_all.cend() ? QString() : it->partnerId(m_userId);
}

void ChannelsModel::reorder()
{
    arrange(m_all);
    merge(visibleChats());
}

void ChannelsModel::arrange(QVector<Channel> &channels) const
{
    m_drafts->applyTo(channels);
    m_categories->applyTo(channels);
    std::sort(channels.begin(), channels.end(), channelLessThan);
}

// An answer to a refresh() under way is older than this change.
void ChannelsModel::setMuted(const QString &channelId, bool muted)
{
    ++m_request;
    m_refreshing = false;
    showMuted(channelId, muted);
    const int request = m_request;
    m_api->put(notifyPath(channelId), mutedBody(muted),
               [this, channelId, muted, request](const ApiResponse &response) {
                   if (request != m_request)
                       return;
                   if (!response.ok()) {
                       showMuted(channelId, !muted);
                       emit changeFailed(response.error.message);
                   }
                   refresh(); // the unread count
               });
}

void ChannelsModel::showMuted(const QString &channelId, bool muted)
{
    for (Channel &channel : m_all) {
        if (channel.id != channelId)
            continue;
        channel.muted = muted;
        if (muted)
            channel.unreadCount = channel.mentionCount;
    }
    reorder();
}

void ChannelsModel::clear()
{
    ++m_request;
    setBusy(false);
    m_all.clear();
    m_unreadSince.clear();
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
    fetchExtras(channels, request);
}

// The drafts and the categories, both at once. The list is shown also when
// they could not be fetched. The scheduled messages follow when they are
// there.
void ChannelsModel::fetchExtras(const QVector<Channel> &channels, int request)
{
    auto waiting = std::make_shared<int>(2);
    auto done = [this, waiting, channels, request]() {
        if (--*waiting == 0 && request == m_request)
            fetchPartnerNames(channels, request);
    };
    m_drafts->fetch(m_teamId, done);
    m_categories->fetch(m_teamId, done);
    m_scheduled->fetch(m_teamId);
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
        if (m_channels.at(row).id == channelId && m_channels.at(row).scheduledId.isEmpty())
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
        rememberSections(chats);
        limitDirect(chats, MaxDirectMessages);
        chats = collapse(chats);
        addScheduled(chats);
        return chats;
    }
    std::copy_if(m_all.cbegin(), m_all.cend(), std::back_inserter(chats),
                 [this](const Channel &channel) { return matches(channel); });
    rememberSections(chats);
    return chats;
}

// After the drafts. While the chats are not there yet, nothing is.
void ChannelsModel::addScheduled(QVector<Channel> &rows) const
{
    if (m_all.isEmpty())
        return;
    int row = 0;
    while (row < rows.size() && rows.at(row).shownIn == QLatin1String("drafts"))
        ++row;
    for (const ScheduledPost &post : m_scheduled->posts())
        rows.insert(row++, scheduledRow(post));
}

// The user may have left the chat since.
Channel ChannelsModel::scheduledRow(const ScheduledPost &post) const
{
    const auto chat = std::find_if(m_all.cbegin(), m_all.cend(), [&post](const Channel &channel) {
        return channel.id == post.channelId;
    });
    Channel row;
    row.displayName = tr("Unknown chat");
    if (chat != m_all.cend()) {
        row.id = chat->id;
        row.name = chat->name;
        row.displayName = chat->displayName;
        row.type = chat->type;
    }
    row.draft = post.summary();
    row.shownIn = QStringLiteral("scheduled");
    row.scheduledId = post.id;
    return row;
}

bool ChannelsModel::matches(const Channel &channel) const
{
    return channel.displayName.contains(m_filter, Qt::CaseInsensitive)
           || (!channel.isDirect() && channel.name.contains(m_filter, Qt::CaseInsensitive));
}

QString ChannelsModel::sectionTitle(const QString &section) const
{
    static const QHash<QString, const char *> titles{
        {QStringLiteral("drafts"), QT_TR_NOOP("Drafts")},
        {QStringLiteral("scheduled"), QT_TR_NOOP("Scheduled messages")},
        {QStringLiteral("unreads"), QT_TR_NOOP("Unreads")},
        {QStringLiteral("public"), QT_TR_NOOP("Public channels")},
        {QStringLiteral("private"), QT_TR_NOOP("Private channels")},
        {QStringLiteral("direct"), QT_TR_NOOP("Direct messages")},
    };
    const char *title = titles.value(section);
    return title ? tr(title) : m_categories->name(section);
}

const Channel *ChannelsModel::chatIn(const QString &section) const
{
    const auto it = std::find_if(m_channels.cbegin(), m_channels.cend(),
                                 [&section](const Channel &c) { return c.shownIn == section; });
    return it == m_channels.cend() ? nullptr : &*it;
}

bool ChannelsModel::sectionCollapsible(const QString &section) const
{
    const Channel *chat = chatIn(section);
    return m_filter.isEmpty() && chat && section != QLatin1String("drafts")
           && section != QLatin1String("unreads") && !chat->categoryId.isEmpty();
}

bool ChannelsModel::sectionCollapsed(const QString &section) const
{
    const Channel *chat = chatIn(section);
    return chat && chat->placeholder;
}

void ChannelsModel::toggleSection(const QString &section)
{
    if (!sectionCollapsible(section))
        return;
    const QString categoryId = chatIn(section)->categoryId;
    QTimer::singleShot(0, this, [this, categoryId]() { m_categories->toggleCollapsed(categoryId); });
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
    arrange(channels);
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
// section) the rows in between are replaced.
void ChannelsModel::merge(const QVector<Channel> &channels)
{
    if (!std::equal(channels.cbegin(), channels.cend(), m_channels.cbegin(), m_channels.cend(),
                    sameRow))
        replaceRows(channels);
    for (int row = 0; row < channels.size(); ++row) {
        if (looksTheSame(channels.at(row), m_channels.at(row)))
            continue;
        m_channels[row] = channels.at(row);
        emit dataChanged(index(row), index(row));
    }
    noteArrangement();
}

// Only the rows from the first to the last that is another one now, so the
// list stays where it is scrolled to.
void ChannelsModel::replaceRows(const QVector<Channel> &channels)
{
    const int shorter = qMin(channels.size(), m_channels.size());
    int first = 0;
    while (first < shorter && sameRow(channels.at(first), m_channels.at(first)))
        ++first;
    int tail = 0;
    while (tail < shorter - first
           && sameRow(channels.at(channels.size() - 1 - tail),
                      m_channels.at(m_channels.size() - 1 - tail)))
        ++tail;
    const int removed = m_channels.size() - first - tail;
    const int added = channels.size() - first - tail;
    if (removed > 0) {
        beginRemoveRows(QModelIndex(), first, first + removed - 1);
        m_channels.remove(first, removed);
        endRemoveRows();
    }
    if (added > 0) {
        beginInsertRows(QModelIndex(), first, first + added - 1);
        m_channels = m_channels.mid(0, first) + channels.mid(first, added) + m_channels.mid(first);
        endInsertRows();
    }
    emit countChanged();
}

void ChannelsModel::setChannels(QVector<Channel> channels)
{
    beginResetModel();
    m_channels = std::move(channels);
    endResetModel();
    noteArrangement();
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
