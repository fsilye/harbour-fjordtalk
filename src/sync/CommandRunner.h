// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_COMMANDRUNNER_H
#define FJORDTALK_COMMANDRUNNER_H

#include <QJsonObject>
#include <QObject>

class ApiClient;
struct ApiResponse;

// Runs a slash command ("/away", "/invite @kari ~town") in a chat
// (POST /api/v4/commands/execute). What it answers only the user sees comes
// as an ephemeral message (typingWatcher → postsModel). Some commands lead
// somewhere (goto_location): a chat on the server opens (opened), another
// link is given to the web browser (linkFound). Direct and group messages
// belong to no team, so the user's first team is used for them when the
// chat was not opened from a team's list. One command at a time.
// QML: "commandRunner".
class CommandRunner : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit CommandRunner(ApiClient *api, QObject *parent = nullptr);

    bool busy() const;
    void setUserId(const QString &userId);

    // Starts with "/": not to be posted, but run.
    Q_INVOKABLE bool isCommand(const QString &message) const;
    // rootId: the thread written in, or empty.
    Q_INVOKABLE void run(const QString &message, const QString &channelId,
                         const QString &channelType, const QString &teamId,
                         const QString &rootId);

public slots:
    // What is still to come is ignored.
    void cancel();

signals:
    void busyChanged();
    // The command has been run, in a chat and thread (rootId); after opened
    // or linkFound when it leads somewhere. trigger: e.g. "/leave".
    void done(const QString &trigger, const QString &channelId, const QString &rootId);
    void failed(const QString &message);
    void opened(const QString &channelId, const QString &name, const QString &type,
                const QString &teamId);
    void linkFound(const QString &url);

private:
    void runInTeam(const QJsonObject &args, int request);
    void onRun(const ApiResponse &response, const QJsonObject &args, int request);
    void goTo(const QString &location, const QJsonObject &args, int request);
    QString pathOnServer(const QString &location) const;
    void openChannel(const QString &teamName, const QString &name, const QJsonObject &args,
                     int request);
    void openDirect(const QString &username, const QJsonObject &args, int request);
    void onDirect(const ApiResponse &response, const QString &username,
                  const QJsonObject &args, int request);
    void finish(const QJsonObject &args, int request);
    void setBusy(bool busy);

    ApiClient *m_api;
    QString m_userId;
    int m_request = 0;
    bool m_busy = false;
};

#endif // FJORDTALK_COMMANDRUNNER_H
