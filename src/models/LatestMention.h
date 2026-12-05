// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_LATESTMENTION_H
#define FJORDTALK_LATESTMENTION_H

#include "auth/Account.h"
#include "network/AccountClients.h"

#include <QDateTime>
#include <QJsonObject>
#include <QHash>
#include <QObject>
#include <QSet>
#include <QStringList>

class AccountsModel;
struct ApiResponse;

// The newest message on any server the user is logged in to that mentions
// the user (Personal: "@username"), everyone (Everyone: "@all", "@here" or
// "@channel") or one of the user's keywords (Keywords: the mention keys of
// the user's notification settings, notify_props.mention_keys from
// /users/me, without the username), for the cover. The user's own messages
// and system messages do not count. Personal and Keywords search every
// team (POST /teams/{id}/posts/search; keywords as an "or" search).
// Everyone cannot: "all" and "here" are stop words for the server's
// full-text search, so it reads the latest ScanPosts messages of the
// ScanChannels most recently active chats of every team instead. Each hit
// is checked for the mention itself, which becomes "match". The newest is then named: its author (/users/{id}) and its chat
// (/channels/{id}). The last result stays until a reload() finds a newer
// one or the user logs out (clear()).
// QML: "latestMention", "latestAllMention" and "latestKeywordMention".
class LatestMention : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool found READ found NOTIFY changed)
    Q_PROPERTY(QString author READ author NOTIFY changed)
    Q_PROPERTY(QString channelName READ channelName NOTIFY changed)
    Q_PROPERTY(QString place READ place NOTIFY changed) // "Server · Team"
    Q_PROPERTY(QString snippet READ snippet NOTIFY changed)
    Q_PROPERTY(QDateTime createdAt READ createdAt NOTIFY changed)
    // What was mentioned, as written: "@here", a keyword.
    Q_PROPERTY(QString match READ match NOTIFY changed)

public:
    enum Kind { Personal, Everyone, Keywords };

    static constexpr int ScanChannels = 8;
    static constexpr int ScanPosts = 60;

    LatestMention(Kind kind, AccountsModel *accounts, QObject *parent = nullptr);

    bool busy() const;
    bool found() const;
    QString author() const;
    QString channelName() const;
    QString place() const;
    QString snippet() const;
    QDateTime createdAt() const;
    QString match() const;

    Q_INVOKABLE void reload();
    // Asks the app to open the message (openRequested), deferred so the
    // page stack is never rebuilt inside a handler.
    Q_INVOKABLE void requestOpen();

public slots:
    void clear();

signals:
    void busyChanged();
    void changed();
    // postAt: the message's time in ms since the epoch (a double for QML).
    void openRequested(const QString &accountId, const QString &channelId, const QString &name,
                       const QString &type, const QString &postId, double postAt);

private:
    struct Hit
    {
        Account account;
        QString place;
        QJsonObject post;
        QString match;
        QString author;
        QString channelName;
        QString channelType;
    };

    QStringList mentionWords(const Account &account) const;
    QString searchTerms(const Account &account) const;
    // The mention in the post as written, or empty when there is none.
    QString mentionIn(const Account &account, const QJsonObject &post) const;
    void fetchKeywords(const Account &account, int generation);
    void fetchTeams(const Account &account, int generation);
    void searchTeam(const Account &account, const QString &teamId, const QString &place,
                    int generation);
    void scanTeam(const Account &account, const QString &teamId, const QString &place,
                  int generation);
    void scanChannel(const Account &account, const QString &channelId, const QString &place,
                     int generation);
    void consider(const Account &account, const QString &place, const QJsonObject &results);
    void nameAuthor(Hit hit, int generation);
    void nameChannel(Hit hit, int generation);
    void show(const Hit &hit);
    void startRequest();
    void finishRequest(int generation);

    Kind m_kind;
    AccountsModel *m_accounts;
    AccountClients m_clients;
    Hit m_best;   // the newest hit of the running search
    Hit m_result; // what is shown
    QHash<QString, QStringList> m_keywords; // account id -> mention keys
    QSet<QString> m_scanned; // chats read by the running scan (account/channel)
    int m_generation = 0; // replies from an earlier reload() are ignored
    int m_pending = 0;
};

#endif // FJORDTALK_LATESTMENTION_H
