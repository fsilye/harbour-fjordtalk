// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// When scheduled messages can be used, and the requests, follow Mattermost
// Mobile (app/queries/servers/scheduled_post.ts, app/client/rest/
// scheduled_post.ts, app/actions/remote/scheduled_post.ts, Copyright (c)
// 2015-present Mattermost, Inc., Apache-2.0).

#ifndef FJORDTALK_SCHEDULEDPOSTS_H
#define FJORDTALK_SCHEDULEDPOSTS_H

#include "core/ScheduledPost.h"

#include <QObject>
#include <QStringList>
#include <QVector>

class ApiClient;
struct ApiResponse;

// The messages the active server will send for the user later. They are kept
// and sent by the server, so the phone may be off then. ChannelsModel lists
// them in the section Scheduled messages.
// QML: "scheduledPosts".
class ScheduledPosts : public QObject
{
    Q_OBJECT
    // The server has them turned on, and a license. False until it has told.
    Q_PROPERTY(bool enabled READ enabled NOTIFY enabledChanged)
    Q_PROPERTY(bool sending READ sending NOTIFY sendingChanged)

public:
    explicit ScheduledPosts(ApiClient *api, QObject *parent = nullptr);

    bool enabled() const;
    bool sending() const;
    // Of the team last fetched and of all direct messages, soonest first.
    QVector<ScheduledPost> posts() const;

    // Another user or server: forgets everything.
    void setUserId(const QString &userId);
    // The team's and all direct messages', when the server has them.
    void fetch(const QString &teamId);

    // Asks whether the server has them, until it has answered.
    Q_INVOKABLE void check();
    // at: ms since the epoch. Answered by scheduled() or scheduleFailed().
    Q_INVOKABLE void schedule(const QString &channelId, const QString &rootId,
                              const QString &message, const QStringList &fileIds, double at);
    // Gone from the list at once; back when that fails (removeFailed()).
    Q_INVOKABLE void remove(const QString &id);

signals:
    void enabledChanged();
    void sendingChanged();
    void changed(); // posts()
    void scheduled(const QString &channelId, const QString &rootId);
    void scheduleFailed(const QString &channelId, const QString &message);
    void removeFailed(const QString &message);

private:
    void checkLicense(int generation);
    void setEnabled(bool enabled);
    void setSending(bool sending);
    void setPosts(const QVector<ScheduledPost> &posts);
    void fetchNow();
    void onScheduled(const ApiResponse &response, const QString &channelId,
                     const QString &rootId);
    void onRemoved(const ApiResponse &response);

    ApiClient *m_api;
    QVector<ScheduledPost> m_posts;
    QString m_userId;
    QString m_teamId;
    int m_generation = 0; // answers for an earlier user are ignored
    int m_edits = 0;      // a list from before a change is ignored
    int m_removing = 0;   // requests under way
    bool m_enabled = false;
    bool m_known = false; // the server has told whether it has them
    bool m_checking = false;
    bool m_sending = false;
};

#endif // FJORDTALK_SCHEDULEDPOSTS_H
