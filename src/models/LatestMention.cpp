// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "LatestMention.h"
#include "AccountsModel.h"
#include "core/Channel.h"
#include "core/Post.h"
#include "network/ApiClient.h"

#include <QJsonArray>
#include <QRegularExpression>
#include <QTimer>

#include <algorithm>

namespace {

const QString TeamsPath = QStringLiteral("/api/v4/users/me/teams");
const QString MePath = QStringLiteral("/api/v4/users/me");
const int SearchPageSize = 20;

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

qint64 createdAtOf(const QJsonObject &post)
{
    return static_cast<qint64>(post.value(QStringLiteral("create_at")).toDouble());
}

QJsonObject searchBody(const QString &terms, bool anyWord)
{
    return QJsonObject{{QStringLiteral("terms"), terms},
                       {QStringLiteral("is_or_search"), anyWord},
                       {QStringLiteral("time_zone_offset"), 0},
                       {QStringLiteral("include_deleted_channels"), false},
                       {QStringLiteral("page"), 0},
                       {QStringLiteral("per_page"), SearchPageSize}};
}

// The user's keywords from the notification settings ("key1,key2"),
// without the username, which is mentioned anyway.
QStringList keywordsOf(const QJsonObject &me)
{
    const QString username = text(me, "username");
    const QJsonObject notify = me.value(QStringLiteral("notify_props")).toObject();
    QStringList keywords;
    for (const QString &key : text(notify, "mention_keys").split(QLatin1Char(','))) {
        const QString word = key.trimmed();
        if (!word.isEmpty() && word.compare(username, Qt::CaseInsensitive) != 0
            && word.compare(QStringLiteral("@") + username, Qt::CaseInsensitive) != 0)
            keywords.append(word);
    }
    keywords.removeDuplicates();
    return keywords;
}

} // namespace

LatestMention::LatestMention(Kind kind, AccountsModel *accounts, QObject *parent)
    : QObject(parent)
    , m_kind(kind)
    , m_accounts(accounts)
{
}

bool LatestMention::busy() const
{
    return m_pending > 0;
}

bool LatestMention::found() const
{
    return !m_result.post.isEmpty();
}

QString LatestMention::author() const
{
    return m_result.author;
}

QString LatestMention::channelName() const
{
    return m_result.channelName;
}

QString LatestMention::place() const
{
    return m_result.place;
}

QString LatestMention::snippet() const
{
    return found() ? Post::fromJson(m_result.post).snippet() : QString();
}

QString LatestMention::match() const
{
    return m_result.match;
}

QDateTime LatestMention::createdAt() const
{
    return found() ? QDateTime::fromMSecsSinceEpoch(createdAtOf(m_result.post)) : QDateTime();
}

void LatestMention::reload()
{
    if (busy())
        return;
    ++m_generation;
    m_best = Hit();
    m_scanned.clear();
    const QList<Account> accounts = m_accounts->loggedInAccounts();
    if (accounts.isEmpty())
        clear();
    for (const Account &account : accounts) {
        if (m_kind == Keywords)
            fetchKeywords(account, m_generation);
        else
            fetchTeams(account, m_generation);
    }
}

void LatestMention::requestOpen()
{
    if (!found())
        return;
    const Hit hit = m_result;
    QTimer::singleShot(0, this, [this, hit]() {
        emit openRequested(hit.account.id, text(hit.post, "channel_id"), hit.channelName,
                           hit.channelType, text(hit.post, "id"),
                           static_cast<double>(createdAtOf(hit.post)));
    });
}

void LatestMention::clear()
{
    ++m_generation;
    const bool wasBusy = busy();
    m_pending = 0;
    m_best = Hit();
    m_result = Hit();
    emit changed();
    if (wasBusy)
        emit busyChanged();
}

QStringList LatestMention::mentionWords(const Account &account) const
{
    switch (m_kind) {
    case Everyone:
        return {QStringLiteral("@all"), QStringLiteral("@here"), QStringLiteral("@channel")};
    case Keywords:
        return m_keywords.value(account.id);
    default:
        return {QStringLiteral("@") + account.username};
    }
}

// Keywords of several words are searched as phrases.
QString LatestMention::searchTerms(const Account &account) const
{
    QStringList terms;
    for (const QString &word : mentionWords(account))
        terms.append(word.contains(QLatin1Char(' ')) ? QStringLiteral("\"%1\"").arg(word) : word);
    return terms.join(QLatin1Char(' '));
}

// A mention as a word of its own: not part of an e-mail address or a
// longer word or username. Case does not matter, as in Mattermost.
QString LatestMention::mentionIn(const Account &account, const QJsonObject &post) const
{
    QStringList words;
    for (const QString &word : mentionWords(account))
        words.append(QRegularExpression::escape(word));
    if (words.isEmpty())
        return QString();
    const QRegularExpression mention(
        QStringLiteral("(^|[^\\w.@-])(%1)(?![\\w-])").arg(words.join(QLatin1Char('|'))),
        QRegularExpression::CaseInsensitiveOption);
    return mention.match(text(post, "message")).captured(2);
}

void LatestMention::fetchKeywords(const Account &account, int generation)
{
    startRequest();
    m_clients.clientFor(account)->get(MePath, [=](const ApiResponse &response) {
        if (generation != m_generation)
            return;
        const QStringList keywords = keywordsOf(response.json.object());
        m_keywords.insert(account.id, keywords);
        if (!keywords.isEmpty())
            fetchTeams(account, generation);
        finishRequest(generation);
    });
}

void LatestMention::fetchTeams(const Account &account, int generation)
{
    startRequest();
    m_clients.clientFor(account)->get(TeamsPath, [=](const ApiResponse &response) {
        if (generation != m_generation)
            return;
        for (const QJsonValue &value : response.json.array()) {
            const QJsonObject team = value.toObject();
            const QString place = account.displayName() + QStringLiteral(" · ")
                                  + text(team, "display_name");
            if (m_kind == Everyone)
                scanTeam(account, text(team, "id"), place, generation);
            else
                searchTeam(account, text(team, "id"), place, generation);
        }
        finishRequest(generation);
    });
}

void LatestMention::searchTeam(const Account &account, const QString &teamId,
                               const QString &place, int generation)
{
    const QString path = QStringLiteral("/api/v4/teams/%1/posts/search").arg(teamId);
    const QJsonObject body = searchBody(searchTerms(account), m_kind == Keywords);
    startRequest();
    m_clients.clientFor(account)->post(path, body, [=](const ApiResponse &response) {
        if (generation != m_generation)
            return;
        if (response.ok())
            consider(account, place, response.json.object());
        finishRequest(generation);
    });
}

// The team's most recently active chats (direct messages come with every
// team and are read once).
void LatestMention::scanTeam(const Account &account, const QString &teamId,
                             const QString &place, int generation)
{
    const QString path = QStringLiteral("/api/v4/users/me/teams/%1/channels").arg(teamId);
    startRequest();
    m_clients.clientFor(account)->get(path, [=](const ApiResponse &response) {
        if (generation != m_generation)
            return;
        QVector<Channel> channels = Channel::listFromJson(response.json.array());
        std::sort(channels.begin(), channels.end(), [](const Channel &a, const Channel &b) {
            return a.lastPostAt > b.lastPostAt;
        });
        for (int i = 0; i < channels.size() && i < ScanChannels; ++i)
            scanChannel(account, channels.at(i).id, place, generation);
        finishRequest(generation);
    });
}

void LatestMention::scanChannel(const Account &account, const QString &channelId,
                                const QString &place, int generation)
{
    const QString key = account.id + QLatin1Char('/') + channelId;
    if (m_scanned.contains(key))
        return;
    m_scanned.insert(key);
    const QString path = QStringLiteral("/api/v4/channels/%1/posts?page=0&per_page=%2")
                             .arg(channelId)
                             .arg(ScanPosts);
    startRequest();
    m_clients.clientFor(account)->get(path, [=](const ApiResponse &response) {
        if (generation != m_generation)
            return;
        if (response.ok())
            consider(account, place, response.json.object());
        finishRequest(generation);
    });
}

// Keeps the newest hit by someone else; system messages do not count.
void LatestMention::consider(const Account &account, const QString &place,
                             const QJsonObject &results)
{
    const QJsonObject posts = results.value(QStringLiteral("posts")).toObject();
    for (const QJsonValue &value : posts) {
        const QJsonObject post = value.toObject();
        if (text(post, "user_id") == account.userId || !text(post, "type").isEmpty()
            || post.value(QStringLiteral("delete_at")).toDouble() != 0
            || createdAtOf(post) <= createdAtOf(m_best.post))
            continue;
        const QString match = mentionIn(account, post);
        if (!match.isEmpty())
            m_best = Hit{account, place, post, match, QString(), QString(), QString()};
    }
}

void LatestMention::nameAuthor(Hit hit, int generation)
{
    const QString path = QStringLiteral("/api/v4/users/%1").arg(text(hit.post, "user_id"));
    startRequest();
    m_clients.clientFor(hit.account)->get(path, [=](const ApiResponse &response) mutable {
        if (generation != m_generation)
            return;
        hit.author = text(response.json.object(), "username");
        nameChannel(hit, generation);
        finishRequest(generation);
    });
}

// A direct message is named after its other user, here the author; a
// group message keeps the server's name (its members) when it has one.
// Both belong to the server, not to one team.
void LatestMention::nameChannel(Hit hit, int generation)
{
    const QString path = QStringLiteral("/api/v4/channels/%1").arg(text(hit.post, "channel_id"));
    startRequest();
    m_clients.clientFor(hit.account)->get(path, [=](const ApiResponse &response) mutable {
        if (generation != m_generation)
            return;
        const Channel channel = Channel::fromJson(response.json.object());
        hit.channelType = channel.type;
        const bool named = !channel.displayName.isEmpty() && channel.type != QLatin1String("D");
        hit.channelName = named ? channel.displayName : hit.author;
        if (channel.isDirect())
            hit.place = hit.account.displayName();
        show(hit);
        finishRequest(generation);
    });
}

void LatestMention::show(const Hit &hit)
{
    m_result = hit;
    emit changed();
}

void LatestMention::startRequest()
{
    if (m_pending++ == 0)
        emit busyChanged();
}

// When the search is done, the newest hit is named and shown. Without a
// hit (or when the servers could not be reached) the last result stays.
void LatestMention::finishRequest(int generation)
{
    if (m_pending == 0 || --m_pending > 0)
        return;
    const Hit best = m_best;
    m_best = Hit();
    if (!best.post.isEmpty()) {
        nameAuthor(best, generation);
        return;
    }
    emit busyChanged();
}
