// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// What is told about and what is not follows Mattermost: nothing from muted
// chats, nothing while the user is on Do Not Disturb. The events and when a
// notification goes away follow Mattermost Mobile (app/actions/websocket,
// app/init/push_notifications.ts, Copyright (c) 2015-present Mattermost,
// Inc., Apache-2.0).

#ifndef FJORDTALK_ACCOUNTALERTS_H
#define FJORDTALK_ACCOUNTALERTS_H

#include "auth/Account.h"
#include "core/Alert.h"
#include "core/Channel.h"
#include "network/EventStream.h"

#include <QHash>
#include <QObject>
#include <QVector>

#include <functional>

class ApiClient;
struct ApiResponse;

// Finds the messages on one server that the user wants to know about, with
// a connection of its own (EventStream). Before a message is told about, the
// server is asked whether the chat is muted or has been read meanwhile, and
// for the user's status, so nothing of that has to be kept up to date here.
//
// After every connection, and with check(), catchUp() looks for what was
// missed: the chats with messages since the last time that mention the user.
// The first one only notes where it starts. It also tells what has been read
// elsewhere, which some servers do not send as an event.
class AccountAlerts : public QObject
{
    Q_OBJECT

public:
    static constexpr int LongestRetrySeconds = 300;

    // Whether the user wants to know about it.
    using Filter = std::function<bool(const Alert &)>;

    AccountAlerts(const Account &account, Filter wanted, QObject *parent = nullptr);

    Account account() const;
    bool busy() const;
    // Looks after the connection and catches up when something may have been
    // missed; thorough: in any case.
    void check(bool thorough);
    // Follow the user's push settings in Mattermost: also tell about every
    // message in chats set to all messages (Activity) and about replies in
    // threads the user follows (Reply), and about nothing where Mattermost
    // sends none.
    void setFollowServer(bool follow);

signals:
    void found(const QVector<Alert> &alerts); // oldest first
    // The chat, or the thread, has been read up to this time (ms).
    void channelRead(const QString &channelId, qint64 until);
    void threadRead(const QString &rootId, qint64 until);
    void deleted(const QString &postId);
    void busyChanged();

private:
    struct Chat
    {
        Channel channel;
        QJsonObject member; // the user's own record
    };
    using Step = void (AccountAlerts::*)();

    void onEvent(const QString &event, const QJsonObject &data);
    void onPosted(const QJsonObject &data);
    bool classify(Alert &alert, const QJsonObject &data, const QString &message) const;
    bool worthAsking(const Alert &alert) const;
    bool allowed(const Alert &alert, const QJsonObject &member) const;
    QString pushLevel(const QJsonObject &member) const;
    void onViewed(const QJsonObject &data);
    void onMemberUpdated(const QJsonObject &member);
    void onUserUpdated(const QJsonObject &user);
    void confirm(const Alert &alert);
    void confirmStatus(const Alert &alert);
    void giveUp(const Alert &alert);
    bool isNews(const QJsonObject &post) const;

    void catchUp();
    void ask(const QString &path, std::function<void(const ApiResponse &)> handler);
    void answered(const ApiResponse &response, std::function<void(const ApiResponse &)> handler);
    void readUser(const QJsonObject &me);
    void askForTeam(const QString &teamId);
    void readMembers(const QVector<Channel> &channels, const QJsonArray &members);
    void readChats();
    bool mayHaveNews(const Chat &chat) const;
    void readPosts(const Chat &chat, const QJsonObject &posts);
    void considerMissed(const Chat &chat, const QJsonObject &post);
    void nameAuthors();
    void readNames(const QJsonArray &users);
    void finishCatchUp();
    void setWork(int work);

    Account m_account;
    ApiClient *m_api; // its own: the answers end with this object
    Filter m_wanted;
    EventStream m_stream;
    QString m_username;
    QStringList m_keywords;
    bool m_everyone = true; // @all, @here and @channel count for the user
    // The user's mobile push settings in Mattermost; a chat may have its own.
    QString m_push = QStringLiteral("mention");     // "all", "mention" or "none"
    QString m_pushThreads = QStringLiteral("all");  // replies in followed threads
    bool m_followServer = false;

    QHash<QString, qint64> m_handled; // post id -> its time; not again
    qint64 m_completeTo = 0;          // nothing is missing up to then
    bool m_outdated = false;          // something may be missing

    // While catching up:
    QHash<QString, Chat> m_chats;
    QVector<Alert> m_missed;
    Step m_next = nullptr; // when all answers of this step are there
    int m_waiting = 0;
    qint64 m_newest = 0;
    bool m_failed = false;
    bool m_again = false; // connected meanwhile
    bool m_silent = false; // Do Not Disturb

    int m_work = 0; // see busy()
};

#endif // FJORDTALK_ACCOUNTALERTS_H
