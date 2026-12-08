// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// The requests follow Mattermost Mobile (app/client/rest/scheduled_post.ts,
// app/actions/remote/scheduled_post.ts, Copyright (c) 2015-present
// Mattermost, Inc., Apache-2.0).

#ifndef FJORDTALK_SCHEDULEDPOSTS_H
#define FJORDTALK_SCHEDULEDPOSTS_H

#include "core/ScheduledPost.h"

#include <QObject>
#include <QStringList>
#include <QVector>

class ApiClient;
class ServerFeatures;
struct ApiResponse;

// The messages the active server will send for the user later. They are kept
// and sent by the server, so the phone may be off then. ChannelsModel lists
// them in the section Scheduled messages.
// QML: "scheduledPosts".
class ScheduledPosts : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool sending READ sending NOTIFY sendingChanged)

public:
    ScheduledPosts(ApiClient *api, ServerFeatures *features, QObject *parent = nullptr);

    bool sending() const;
    // Of the team last fetched and of all direct messages, soonest first.
    QVector<ScheduledPost> posts() const;

    // Another user or server: forgets everything.
    void setUserId(const QString &userId);
    // The team's and all direct messages', when the server has them.
    void fetch(const QString &teamId);

    // at: ms since the epoch; priority: see PostPriority. Answered by
    // scheduled() or scheduleFailed().
    Q_INVOKABLE void schedule(const QString &channelId, const QString &rootId,
                              const QString &message, const QStringList &fileIds, double at,
                              const QString &priority = QString());
    // Gone from the list at once; back when that fails (removeFailed()).
    Q_INVOKABLE void remove(const QString &id);

signals:
    void sendingChanged();
    void changed(); // posts()
    // The server has the message: its draft can go. Comes before scheduled(),
    // as QML hears a signal before C++ does, and the page then shows the
    // draft that is left.
    void accepted(const QString &channelId, const QString &rootId);
    void scheduled(const QString &channelId, const QString &rootId);
    void scheduleFailed(const QString &channelId, const QString &message);
    void removeFailed(const QString &message);

private:
    void setSending(bool sending);
    void setPosts(const QVector<ScheduledPost> &posts);
    void fetchNow();
    void onScheduled(const ApiResponse &response, const QString &channelId,
                     const QString &rootId);
    void onRemoved(const ApiResponse &response);

    ApiClient *m_api;
    ServerFeatures *m_features;
    QVector<ScheduledPost> m_posts;
    QString m_userId;
    QString m_teamId;
    int m_generation = 0; // answers for an earlier user are ignored
    int m_edits = 0;      // a list from before a change is ignored
    int m_removing = 0;   // requests under way
    bool m_sending = false;
};

#endif // FJORDTALK_SCHEDULEDPOSTS_H
