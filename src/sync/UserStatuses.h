// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_USERSTATUSES_H
#define FJORDTALK_USERSTATUSES_H

#include <QHash>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <QTimer>

class ApiClient;
struct ApiResponse;

// Whether other people on the active server are "online", "away", "dnd"
// (Do Not Disturb) or "offline", for the coloured dot on their pictures
// (StatusDot). Mattermost's WebSocket tells a user only about their own
// status, so, like Mattermost's web app, this asks the server (POST
// /api/v4/users/status/ids) for the users on screen: at once for those
// not asked about yet (watch()), then all of them every RefreshSeconds
// while the app is in front, and when it comes to the front again.
// QML: "userStatuses".
class UserStatuses : public QObject
{
    Q_OBJECT
    // Grows when a status changes, for QML bindings to call status() again.
    Q_PROPERTY(int revision READ revision NOTIFY changed)

public:
    static constexpr int RefreshSeconds = 60;
    // Ids per request.
    static constexpr int BatchSize = 200;

    explicit UserStatuses(ApiClient *api, QObject *parent = nullptr);

    int revision() const;

    // "online", "away", "dnd", "offline", or empty while not known.
    Q_INVOKABLE QString status(const QString &userId) const;
    // Keeps the user's status known from now on.
    Q_INVOKABLE void watch(const QString &userId);
    // watch() and status() in one, for QML bindings. It only starts a
    // timer, so a binding may call it.
    Q_INVOKABLE QString track(const QString &userId);

    // The user's own status, as soon as they change it here.
    void setStatus(const QString &userId, const QString &status);

public slots:
    // A new login, logout or server: forgets everyone.
    void clear();
    void refresh();

signals:
    void changed();

private:
    void fetch(const QStringList &userIds);
    void store(const ApiResponse &response, int generation);
    void fetchNew();
    void followApplication();

    ApiClient *m_api;
    QHash<QString, QString> m_statuses; // user id -> status
    QSet<QString> m_watched;
    QStringList m_new; // watched, not asked about yet
    QTimer m_soon;     // gathers watch() calls into one request
    QTimer m_refresh;
    int m_revision = 0;
    int m_generation = 0; // replies from before clear() are dropped
};

#endif // FJORDTALK_USERSTATUSES_H
