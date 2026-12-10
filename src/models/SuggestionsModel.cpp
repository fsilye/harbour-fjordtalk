// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "SuggestionsModel.h"
#include "AgentsModel.h"
#include "EmojiModel.h"
#include "core/Channel.h"
#include "core/EmojiData.h"
#include "core/SlashCommand.h"
#include "core/UserDetails.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QSet>
#include <QUrl>

#include <algorithm>

namespace {

const QString People = QStringLiteral("@");
const QString Channels = QStringLiteral("~");
const QString Commands = QStringLiteral("/");

QString encoded(const QString &text)
{
    return QString::fromLatin1(QUrl::toPercentEncoding(text));
}

} // namespace

SuggestionsModel::SuggestionsModel(ApiClient *api, UserDirectory *users, EmojiModel *emoji,
                                   AgentsModel *agents, QObject *parent)
    : QAbstractListModel(parent)
    , m_api(api)
    , m_users(users)
    , m_emoji(emoji)
    , m_agents(agents)
{
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &SuggestionsModel::run);
}

int SuggestionsModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant SuggestionsModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size())
        return QVariant();
    const Suggestion &row = m_rows.at(index.row());
    switch (role) {
    case KindRole: return row.kind;
    case TitleRole: return row.title;
    case DetailRole: return row.detail;
    case ImageUrlRole: return row.imageUrl;
    default: return QVariant();
    }
}

QHash<int, QByteArray> SuggestionsModel::roleNames() const
{
    return {
        {KindRole, "kind"},
        {TitleRole, "title"},
        {DetailRole, "detail"},
        {ImageUrlRole, "imageUrl"},
    };
}

void SuggestionsModel::setChat(const QString &channelId, const QString &channelType,
                               const QString &teamId, const QString &rootId)
{
    m_rootId = rootId;
    if (m_channelId == channelId && (teamId.isEmpty() || teamId == m_teamId))
        return;
    m_channelId = channelId;
    m_channelType = channelType;
    m_teamId = teamId;
}

void SuggestionsModel::search(const QString &trigger, const QString &term)
{
    ++m_request;
    m_trigger = trigger;
    m_term = term.toLower();
    m_written = term;
    const bool arguments = trigger == Commands && term.contains(QLatin1Char(' '));
    const bool fromServer = trigger == People || trigger == Channels || arguments;
    m_timer.start(fromServer && trigger == m_shownTrigger ? SearchDelay : 0);
}

QString SuggestionsModel::pick(int row)
{
    if (row < 0 || row >= m_rows.size())
        return QString();
    const Suggestion &suggestion = m_rows.at(row);
    return suggestion.emojiIndex >= 0 ? m_emoji->use(suggestion.emojiIndex) : suggestion.text;
}

void SuggestionsModel::clear()
{
    ++m_request;
    m_timer.stop();
    m_channelId.clear();
    m_commandsTeam.clear(); // new commands may have come
    m_trigger.clear();
    show({});
}

// The rows of another kind of word go away at once.
void SuggestionsModel::run()
{
    if (m_trigger != m_shownTrigger) {
        show({});
        m_shownTrigger = m_trigger;
    }
    if (m_trigger == People || m_trigger == Channels || m_trigger == Commands)
        searchWithTeam();
    else if (!m_trigger.isEmpty())
        showEmojis();
}

void SuggestionsModel::searchWithTeam()
{
    if (m_teamId.isEmpty())
        findTeam();
    else if (m_trigger == People)
        searchPeople();
    else if (m_trigger == Channels)
        searchChannels();
    else
        searchCommands();
}

void SuggestionsModel::findTeam()
{
    ask(QStringLiteral("/api/v4/channels/") + m_channelId, [this](const ApiResponse &response) {
        m_teamId = response.json.object().value(QStringLiteral("team_id")).toString();
        if (m_teamId.isEmpty())
            findAnyTeam();
        else
            searchWithTeam();
    });
}

// Direct and group messages belong to no team; the server wants one anyway.
void SuggestionsModel::findAnyTeam()
{
    ask(QStringLiteral("/api/v4/users/me/teams"), [this](const ApiResponse &response) {
        const QJsonObject team = response.json.array().at(0).toObject();
        m_teamId = team.value(QStringLiteral("id")).toString();
        if (!m_teamId.isEmpty())
            searchWithTeam();
    });
}

void SuggestionsModel::ask(const QString &path, std::function<void(const ApiResponse &)> handler)
{
    const int request = m_request;
    m_api->get(path, [this, request, handler](const ApiResponse &response) {
        if (request == m_request)
            handler(response);
    });
}

void SuggestionsModel::searchPeople()
{
    const QString channel =
        m_channelId.isEmpty() ? QString() : QStringLiteral("&in_channel=") + m_channelId;
    const QString path = QStringLiteral("/api/v4/users/autocomplete?in_team=%1%2&limit=%3&name=")
                             .arg(m_teamId, channel)
                             .arg(MaxRows);
    ask(path + encoded(m_term),
        [this](const ApiResponse &response) { showPeople(response.json.object()); });
}

void SuggestionsModel::searchChannels()
{
    const QString path = QStringLiteral("/api/v4/teams/%1/channels/autocomplete?name=").arg(m_teamId);
    ask(path + encoded(m_term),
        [this](const ApiResponse &response) { showChannels(response.json.array()); });
}

// The commands are asked for once a team; the server suggests arguments.
void SuggestionsModel::searchCommands()
{
    if (m_written.contains(QLatin1Char(' '))) {
        searchArguments();
        return;
    }
    if (m_commandsTeam == m_teamId) {
        showCommands();
        return;
    }
    ask(QStringLiteral("/api/v4/commands?team_id=") + m_teamId, [this](const ApiResponse &response) {
        m_commands = response.json.array();
        m_commandsTeam = response.ok() ? m_teamId : QString();
        showCommands();
    });
}

void SuggestionsModel::showCommands()
{
    QVector<Suggestion> rows;
    for (const SlashCommand::Entry &entry : SlashCommand::listed(m_commands, m_term))
        rows.append({QStringLiteral("command"), entry.title, entry.detail, entry.iconUrl, entry.text, -1});
    show(rows);
}

void SuggestionsModel::searchArguments()
{
    const QString path =
        QStringLiteral("/api/v4/teams/%1/commands/autocomplete_suggestions?team_id=%1&channel_id=%2&root_id=%3&user_input=")
            .arg(m_teamId, m_channelId, m_rootId);
    ask(path + encoded(Commands + m_written), [this](const ApiResponse &response) {
        QVector<Suggestion> rows;
        for (const SlashCommand::Entry &entry : SlashCommand::suggested(response.json.array()))
            rows.append({QStringLiteral("command"), entry.title, entry.detail, entry.iconUrl, entry.text, -1});
        show(rows.mid(0, MaxRows));
    });
}

// People outside the chat only once there is a name to find them by. The
// agents come first and only once: they answer wherever they are mentioned.
void SuggestionsModel::showPeople(const QJsonObject &found)
{
    QVector<Suggestion> rows = agents();
    rows += people(found.value(QStringLiteral("users")).toArray(), QString());
    rows += everyone();
    if (!m_term.isEmpty())
        rows += people(found.value(QStringLiteral("out_of_channel")).toArray(),
                       tr("not in this chat"));
    QSet<QString> seen;
    rows.erase(std::remove_if(rows.begin(), rows.end(),
                              [&seen](const Suggestion &row) {
                                  const bool twice = seen.contains(row.text);
                                  seen.insert(row.text);
                                  return twice;
                              }),
               rows.end());
    show(rows);
}

// Those whose username or name starts with what is written.
QVector<SuggestionsModel::Suggestion> SuggestionsModel::agents() const
{
    QVector<Suggestion> rows;
    for (const Agent &agent : m_agents->agents()) {
        if (!agent.username.startsWith(m_term, Qt::CaseInsensitive)
            && !agent.name.startsWith(m_term, Qt::CaseInsensitive))
            continue;
        QStringList about{agent.name == agent.username ? QString() : agent.name, tr("AI agent")};
        about.removeAll(QString());
        const QString text = People + agent.username;
        rows.append({QStringLiteral("agent"), text, about.join(QStringLiteral(" · ")),
                     m_agents->avatarUrl(agent), text, -1});
    }
    return rows.mid(0, MaxRows);
}

QVector<SuggestionsModel::Suggestion> SuggestionsModel::people(const QJsonArray &users,
                                                              const QString &note) const
{
    QVector<Suggestion> rows;
    for (const QJsonValue &value : users) {
        const QJsonObject user = value.toObject();
        m_users->remember(user);
        const QVariantMap details = userDetails(user);
        QStringList about{details.value(QStringLiteral("fullName")).toString(), note};
        about.removeAll(QString());
        Suggestion row;
        row.kind = QStringLiteral("person");
        row.title = row.text = People + details.value(QStringLiteral("username")).toString();
        row.detail = about.join(QStringLiteral(" · "));
        row.imageUrl = m_users->avatarUrl(user.value(QStringLiteral("id")).toString());
        rows.append(row);
    }
    return rows.mid(0, MaxRows);
}

QVector<SuggestionsModel::Suggestion> SuggestionsModel::everyone() const
{
    QVector<Suggestion> rows;
    if (m_channelId.isEmpty() || m_channelType == QLatin1String("D"))
        return rows; // no chat (SearchPage), or one person
    const auto add = [this, &rows](const QString &name, const QString &detail) {
        if (name.startsWith(m_term))
            rows.append({QStringLiteral("everyone"), People + name, detail, QString(), People + name, -1});
    };
    add(QStringLiteral("all"), tr("Notifies everyone in this chat"));
    add(QStringLiteral("channel"), tr("Notifies everyone in this chat"));
    add(QStringLiteral("here"), tr("Notifies everyone online in this chat"));
    return rows;
}

// Those whose name starts with what is written come first.
void SuggestionsModel::showChannels(const QJsonArray &found)
{
    QVector<Channel> channels = Channel::listFromJson(found);
    std::stable_partition(channels.begin(), channels.end(), [this](const Channel &channel) {
        return channel.name.startsWith(m_term)
               || channel.displayName.startsWith(m_term, Qt::CaseInsensitive);
    });
    QVector<Suggestion> rows;
    for (const Channel &channel : channels.mid(0, MaxRows)) {
        const bool closed = channel.type == QLatin1String("P");
        const QString text = Channels + channel.name;
        rows.append({closed ? QStringLiteral("private") : QStringLiteral("public"),
                     channel.displayName, text, QString(), text, -1});
    }
    show(rows);
}

void SuggestionsModel::showEmojis()
{
    const EmojiData &data = EmojiData::instance();
    QVector<Suggestion> rows;
    for (int index : data.search(m_term).mid(0, MaxRows)) {
        const EmojiData::Emoji &emoji = data.emojis().at(index);
        Suggestion row;
        row.kind = QStringLiteral("emoji");
        row.title = QLatin1Char(':') + emoji.names.join(QStringLiteral(": :")) + QLatin1Char(':');
        row.imageUrl = data.imageUrl(emoji.image);
        row.emojiIndex = index;
        rows.append(row);
    }
    show(rows);
}

void SuggestionsModel::show(const QVector<Suggestion> &rows)
{
    if (rows.isEmpty() && m_rows.isEmpty())
        return;
    beginResetModel();
    m_rows = rows;
    endResetModel();
    emit countChanged();
}
