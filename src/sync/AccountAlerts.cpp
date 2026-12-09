// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "AccountAlerts.h"
#include "core/Mentions.h"
#include "network/ApiClient.h"

#include <QDateTime>
#include <QJsonArray>
#include <QSet>

#include <algorithm>

namespace {

const QString MePath = QStringLiteral("/api/v4/users/me");
const QString StatusPath = QStringLiteral("/api/v4/users/me/status");
const QString TeamsPath = QStringLiteral("/api/v4/users/me/teams");
const QString UsersByIdsPath = QStringLiteral("/api/v4/users/ids");

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

qint64 number(const QJsonObject &object, const char *key)
{
    return static_cast<qint64>(object.value(QLatin1String(key)).toDouble());
}

// The user's choice for one chat.
QString choice(const QJsonObject &member, const char *key)
{
    return text(member.value(QStringLiteral("notify_props")).toObject(), key);
}

// A chat's own setting, else the user's.
QString level(const QString &chatValue, const QString &userValue)
{
    return chatValue.isEmpty() || chatValue == QLatin1String("default") ? userValue : chatValue;
}

bool isSilenced(const QJsonObject &member)
{
    return choice(member, "mark_unread") == QLatin1String("mention") // muted
           || choice(member, "push") == QLatin1String("none");
}

// Do Not Disturb, or out of office.
bool wantsQuiet(const QJsonObject &status)
{
    const QString value = text(status, "status");
    return value == QLatin1String("dnd") || value == QLatin1String("ooo");
}

QString memberPath(const QString &channelId)
{
    return QStringLiteral("/api/v4/channels/%1/members/me").arg(channelId);
}

QString postsSincePath(const QString &channelId, qint64 since)
{
    return QStringLiteral("/api/v4/channels/%1/posts?since=%2").arg(channelId).arg(since);
}

} // namespace

AccountAlerts::AccountAlerts(const Account &account, Filter wanted, QObject *parent)
    : QObject(parent)
    , m_account(account)
    , m_api(new ApiClient(this))
    , m_wanted(wanted)
    , m_username(account.username)
{
    m_api->setServer(QUrl(account.server));
    m_api->setToken(account.token);
    m_stream.setLongestRetry(LongestRetrySeconds);
    connect(&m_stream, &EventStream::connected, this, &AccountAlerts::catchUp);
    connect(&m_stream, &EventStream::received, this, &AccountAlerts::onEvent);
    m_stream.open(QUrl(account.server), account.token);
}

Account AccountAlerts::account() const
{
    return m_account;
}

bool AccountAlerts::busy() const
{
    return m_work > 0;
}

void AccountAlerts::check(bool thorough)
{
    if (m_stream.probe() || thorough || m_outdated)
        catchUp();
}

void AccountAlerts::onEvent(const QString &event, const QJsonObject &data)
{
    if (event == QLatin1String("posted"))
        onPosted(data);
    else if (event == QLatin1String("post_deleted"))
        emit deleted(text(EventStream::embedded(data, QStringLiteral("post")).object(), "id"));
    else if (event == QLatin1String("thread_read_changed") && !text(data, "thread_id").isEmpty())
        emit threadRead(text(data, "thread_id"), number(data, "timestamp"));
    else if (event == QLatin1String("multiple_channels_viewed")
             || event == QLatin1String("channel_viewed"))
        onViewed(data);
    else if (event == QLatin1String("channel_member_updated"))
        onMemberUpdated(EventStream::embedded(data, QStringLiteral("channelMember")).object());
    else if (event == QLatin1String("user_updated"))
        onUserUpdated(data.value(QStringLiteral("user")).toObject());
}

// The user changed a chat's settings, maybe on another device.
void AccountAlerts::onMemberUpdated(const QJsonObject &member)
{
    const auto chat = m_chats.find(text(member, "channel_id"));
    if (chat != m_chats.end() && text(member, "user_id") == m_account.userId)
        chat->member = member;
}

// Only the user's own record has the notification settings.
void AccountAlerts::onUserUpdated(const QJsonObject &user)
{
    if (text(user, "id") == m_account.userId && user.contains(QStringLiteral("notify_props")))
        readUser(user);
}

// The server says whom a message mentions, as it knows the user's keywords,
// groups and what is turned off in a channel.
void AccountAlerts::onPosted(const QJsonObject &data)
{
    const QJsonObject post = EventStream::embedded(data, QStringLiteral("post")).object();
    if (!isNews(post))
        return;
    Alert alert = Alert::fromPost(post);
    if (alert.author.isEmpty()) {
        alert.author = text(data, "sender_name");
        if (alert.author.startsWith(QLatin1Char('@')))
            alert.author.remove(0, 1);
    }
    const QString type = text(data, "channel_type");
    alert.setChannel(type == QLatin1String("D") ? alert.author : text(data, "channel_display_name"),
                     type);
    if (!alert.isDirect() && !classify(alert, data, text(post, "message")))
        return;
    m_handled.insert(alert.postId, alert.createdAt); // also when not wanted
    if (m_wanted(alert) && worthAsking(alert))
        confirm(alert);
}

// A mention, else (following the server) a reply in a thread the user
// follows, which the server tells with the event, or any other message.
bool AccountAlerts::classify(Alert &alert, const QJsonObject &data, const QString &message) const
{
    const QJsonArray mentioned = EventStream::embedded(data, QStringLiteral("mentions")).array();
    if (mentioned.contains(m_account.userId)) {
        alert.findKind(message, m_username, m_keywords);
        return true;
    }
    if (!m_followServer)
        return false;
    const QJsonArray followers = EventStream::embedded(data, QStringLiteral("followers")).array();
    alert.kind = !alert.rootId.isEmpty() && followers.contains(m_account.userId) ? Alert::Reply
                                                                                 : Alert::Activity;
    return true;
}

// Not when the chat's settings, as last seen, say no; confirm() looks again.
bool AccountAlerts::worthAsking(const Alert &alert) const
{
    const auto chat = m_chats.constFind(alert.channelId);
    return chat == m_chats.cend() || allowed(alert, chat->member);
}

// What the push settings in Mattermost allow, when they are followed.
bool AccountAlerts::allowed(const Alert &alert, const QJsonObject &member) const
{
    const QString push = pushLevel(member);
    if (m_followServer && push == QLatin1String("none"))
        return false;
    if (alert.kind == Alert::Activity)
        return push == QLatin1String("all");
    if (alert.kind == Alert::Reply)
        return level(choice(member, "push_threads"), m_pushThreads) == QLatin1String("all");
    return true;
}

QString AccountAlerts::pushLevel(const QJsonObject &member) const
{
    return level(choice(member, "push"), m_push);
}

// Up to Mattermost 9 a single chat had an event of its own, without a time.
void AccountAlerts::onViewed(const QJsonObject &data)
{
    const QString channelId = text(data, "channel_id");
    if (!channelId.isEmpty())
        emit channelRead(channelId, QDateTime::currentMSecsSinceEpoch());
    const QJsonObject times = data.value(QStringLiteral("channel_times")).toObject();
    for (auto it = times.constBegin(); it != times.constEnd(); ++it)
        emit channelRead(it.key(), static_cast<qint64>(it.value().toDouble()));
}

// By someone else, and not told about before.
bool AccountAlerts::isNews(const QJsonObject &post) const
{
    const QString id = text(post, "id");
    return !id.isEmpty() && text(post, "user_id") != m_account.userId
           && !text(post, "type").startsWith(QLatin1String("system_"))
           && number(post, "delete_at") == 0 && !m_handled.contains(id);
}

void AccountAlerts::setFollowServer(bool follow)
{
    m_followServer = follow;
}

void AccountAlerts::confirm(const Alert &alert)
{
    setWork(m_work + 1);
    m_api->get(memberPath(alert.channelId), [this, alert](const ApiResponse &response) {
        const QJsonObject member = response.json.object();
        if (!response.ok())
            giveUp(alert);
        else if (!isSilenced(member) && allowed(alert, member)
                 && number(member, "last_viewed_at") < alert.createdAt)
            confirmStatus(alert);
        setWork(m_work - 1);
    });
}

void AccountAlerts::confirmStatus(const Alert &alert)
{
    setWork(m_work + 1);
    m_api->get(StatusPath, [this, alert](const ApiResponse &response) {
        if (!response.ok())
            giveUp(alert);
        else if (!wantsQuiet(response.json.object()))
            emit found({alert});
        setWork(m_work - 1);
    });
}

// The next catchUp() finds it again.
void AccountAlerts::giveUp(const Alert &alert)
{
    m_handled.remove(alert.postId);
    m_outdated = true;
}

void AccountAlerts::catchUp()
{
    if (m_next) {
        m_again = true;
        return;
    }
    m_chats.clear();
    m_missed.clear();
    m_newest = m_completeTo;
    m_failed = false;
    m_again = false;
    m_next = &AccountAlerts::readChats;
    setWork(m_work + 1);
    ask(MePath, [this](const ApiResponse &response) { readUser(response.json.object()); });
    ask(StatusPath, [this](const ApiResponse &response) {
        m_silent = wantsQuiet(response.json.object());
    });
    ask(TeamsPath, [this](const ApiResponse &response) {
        for (const QJsonValue &team : response.json.array())
            askForTeam(text(team.toObject(), "id"));
    });
}

void AccountAlerts::ask(const QString &path, std::function<void(const ApiResponse &)> handler)
{
    ++m_waiting;
    m_api->get(path, [this, handler](const ApiResponse &response) { answered(response, handler); });
}

void AccountAlerts::answered(const ApiResponse &response,
                             std::function<void(const ApiResponse &)> handler)
{
    if (response.ok())
        handler(response);
    else
        m_failed = true;
    if (--m_waiting > 0)
        return;
    const Step step = m_failed ? &AccountAlerts::finishCatchUp : m_next;
    (this->*step)();
}

void AccountAlerts::readUser(const QJsonObject &me)
{
    m_username = text(me, "username");
    m_keywords = Mentions::keywords(me);
    const QJsonObject notify = me.value(QStringLiteral("notify_props")).toObject();
    m_everyone = text(notify, "channel") != QLatin1String("false");
    m_push = level(text(notify, "push"), QStringLiteral("mention"));
    m_pushThreads = level(text(notify, "push_threads"), QStringLiteral("all"));
}

void AccountAlerts::askForTeam(const QString &teamId)
{
    const QString path = QStringLiteral("/api/v4/users/me/teams/%1/channels").arg(teamId);
    ask(path, [this, path](const ApiResponse &response) {
        const QVector<Channel> channels = Channel::listFromJson(response.json.array());
        ask(path + QStringLiteral("/members"), [this, channels](const ApiResponse &members) {
            readMembers(channels, members.json.array());
        });
    });
}

// Direct messages come with every team.
void AccountAlerts::readMembers(const QVector<Channel> &channels, const QJsonArray &members)
{
    QHash<QString, QJsonObject> records;
    for (const QJsonValue &member : members)
        records.insert(text(member.toObject(), "channel_id"), member.toObject());
    for (const Channel &channel : channels) {
        if (records.contains(channel.id))
            m_chats.insert(channel.id, Chat{channel, records.value(channel.id)});
    }
}

void AccountAlerts::readChats()
{
    m_next = &AccountAlerts::nameAuthors;
    QVector<Chat> chats;
    for (const Chat &chat : m_chats) {
        m_newest = qMax(m_newest, chat.channel.lastPostAt);
        if (mayHaveNews(chat))
            chats.append(chat);
        emit channelRead(chat.channel.id, number(chat.member, "last_viewed_at"));
    }
    for (const Chat &chat : chats) {
        ask(postsSincePath(chat.channel.id, m_completeTo), [this, chat](const ApiResponse &posts) {
            readPosts(chat, posts.json.object());
        });
    }
    if (chats.isEmpty())
        finishCatchUp();
}

bool AccountAlerts::mayHaveNews(const Chat &chat) const
{
    return m_completeTo > 0 && !m_silent && chat.channel.lastPostAt > m_completeTo
           && chat.channel.lastPostAt > number(chat.member, "last_viewed_at")
           && (chat.channel.isDirect() || number(chat.member, "mention_count") > 0
               || (m_followServer && pushLevel(chat.member) == QLatin1String("all")))
           && !isSilenced(chat.member)
           && !(m_followServer && pushLevel(chat.member) == QLatin1String("none"));
}

void AccountAlerts::readPosts(const Chat &chat, const QJsonObject &posts)
{
    const QJsonObject all = posts.value(QStringLiteral("posts")).toObject();
    for (const QJsonValue &post : all)
        considerMissed(chat, post.toObject());
}

// "since" also gives older messages that were changed.
void AccountAlerts::considerMissed(const Chat &chat, const QJsonObject &post)
{
    const qint64 seenTo = qMax(m_completeTo, number(chat.member, "last_viewed_at"));
    if (!isNews(post) || number(post, "create_at") <= seenTo)
        return;
    Alert alert = Alert::fromPost(post);
    alert.setChannel(chat.channel.displayName, chat.channel.type);
    if (!alert.isDirect()
        && !alert.findKind(text(post, "message"), m_username, m_keywords)) {
        if (!m_followServer)
            return;
        alert.kind = Alert::Activity; // replies are only told about live
    }
    const QString ignored = choice(chat.member, "ignore_channel_mentions");
    const bool everyone = ignored == QLatin1String("off")
                          || (m_everyone && ignored != QLatin1String("on"));
    if (m_wanted(alert) && allowed(alert, chat.member)
        && (alert.kind != Alert::Everyone || everyone))
        m_missed.append(alert);
}

void AccountAlerts::nameAuthors()
{
    m_next = &AccountAlerts::finishCatchUp;
    QSet<QString> ids;
    for (const Alert &alert : m_missed)
        ids.insert(alert.authorId);
    if (ids.isEmpty()) {
        finishCatchUp();
        return;
    }
    ++m_waiting;
    m_api->post(UsersByIdsPath, QJsonArray::fromStringList(ids.toList()),
                [this](const ApiResponse &response) {
                    answered(response, [this](const ApiResponse &users) {
                        readNames(users.json.array());
                    });
                });
}

void AccountAlerts::readNames(const QJsonArray &users)
{
    QHash<QString, QString> names;
    for (const QJsonValue &user : users)
        names.insert(text(user.toObject(), "id"), text(user.toObject(), "username"));
    for (Alert &alert : m_missed) {
        if (alert.author.isEmpty())
            alert.author = names.value(alert.authorId);
        if (alert.channelType == QLatin1String("D"))
            alert.channelName = alert.author;
    }
}

// What came while this went on is in m_handled, or is found the next time.
void AccountAlerts::finishCatchUp()
{
    m_next = nullptr;
    m_outdated = m_failed;
    QVector<Alert> missed;
    if (!m_failed) {
        missed.swap(m_missed);
        m_completeTo = m_newest;
        for (auto it = m_handled.begin(); it != m_handled.end();)
            it = it.value() <= m_completeTo ? m_handled.erase(it) : it + 1;
    }
    std::sort(missed.begin(), missed.end(), [](const Alert &a, const Alert &b) {
        return a.createdAt < b.createdAt;
    });
    if (!missed.isEmpty())
        emit found(missed);
    if (m_again)
        catchUp();
    setWork(m_work - 1);
}

void AccountAlerts::setWork(int work)
{
    const bool wasBusy = busy();
    m_work = work;
    if (busy() != wasBusy)
        emit busyChanged();
}
