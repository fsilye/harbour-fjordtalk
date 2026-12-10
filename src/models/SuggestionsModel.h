// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// What is suggested, and in which order, follows Mattermost Mobile
// (app/components/autocomplete, Copyright (c) 2015-present Mattermost, Inc.,
// Apache-2.0).

#ifndef FJORDTALK_SUGGESTIONSMODEL_H
#define FJORDTALK_SUGGESTIONSMODEL_H

#include <QAbstractListModel>
#include <QJsonArray>
#include <QJsonObject>
#include <QTimer>
#include <QVector>

#include <functional>

class AgentsModel;
class ApiClient;
class EmojiModel;
class UserDirectory;
struct ApiResponse;

// What can complete the word being written in a chat (see CompletionWord):
// for "@" the AI agents (see AgentsModel), the people in the chat, @all,
// @channel and @here (not in a direct message, nor without a chat, as in
// SearchPage), then people outside it; for "~" channels; for ":" emojis; for "/" the server's slash commands, and
// once the command is written, what the server suggests for its arguments
// (see SlashCommand).
// People and channels come from the server, SearchDelay after the last
// change; until then the earlier suggestions stay.
//
// The rows never change inside search(), which a tap on a suggestion leads
// to. QML: "suggestions".
class SuggestionsModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        KindRole = Qt::UserRole + 1, // "agent", "person", "everyone", "public", "private", "emoji", "command"
        TitleRole,
        DetailRole,
        ImageUrlRole, // a person's, emoji's or command's picture, or empty
    };

    static constexpr int MaxRows = 25; // of each group
    static constexpr int SearchDelay = 200; // ms

    SuggestionsModel(ApiClient *api, UserDirectory *users, EmojiModel *emoji,
                     AgentsModel *agents, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // The chat written in, and the thread (rootId) when in one. Without its
    // team (the chat was not opened from a team's list) that is asked for
    // when needed.
    Q_INVOKABLE void setChat(const QString &channelId, const QString &channelType,
                             const QString &teamId, const QString &rootId = QString());
    // An empty trigger means no suggestions.
    Q_INVOKABLE void search(const QString &trigger, const QString &term);
    // What to write for a row, e.g. "@kari"; counts the use of an emoji.
    Q_INVOKABLE QString pick(int row);

public slots:
    void clear();

signals:
    void countChanged();

private:
    struct Suggestion
    {
        QString kind;
        QString title;
        QString detail;
        QString imageUrl;
        QString text;        // to write
        int emojiIndex = -1; // into EmojiData::emojis()
    };

    void run();
    void searchWithTeam();
    void findTeam();
    void findAnyTeam();
    void ask(const QString &path, std::function<void(const ApiResponse &)> handler);
    void searchPeople();
    void searchChannels();
    void searchCommands();
    void showCommands();
    void searchArguments();
    void showPeople(const QJsonObject &found);
    void showChannels(const QJsonArray &found);
    void showEmojis();
    QVector<Suggestion> agents() const;
    QVector<Suggestion> people(const QJsonArray &users, const QString &note) const;
    QVector<Suggestion> everyone() const;
    void show(const QVector<Suggestion> &rows);

    ApiClient *m_api;
    UserDirectory *m_users;
    EmojiModel *m_emoji;
    AgentsModel *m_agents;
    QVector<Suggestion> m_rows;
    QTimer m_timer;
    QString m_channelId;
    QString m_channelType;
    QString m_teamId;
    QString m_trigger;
    QString m_term;
    QString m_written; // the term as written, not in lowercase
    QString m_rootId;
    QJsonArray m_commands; // of m_commandsTeam
    QString m_commandsTeam;
    QString m_shownTrigger; // what the rows are for
    int m_request = 0; // replies to an earlier search are ignored
};

#endif // FJORDTALK_SUGGESTIONSMODEL_H
