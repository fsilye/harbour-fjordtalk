// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_USERDIRECTORY_H
#define FJORDTALK_USERDIRECTORY_H

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QStringList>

#include <functional>

class ApiClient;
struct ApiResponse;

// Usernames and profile pictures by user id, fetched in bulk with
// POST /api/v4/users/ids and kept until clear() (on login and logout).
// Shared by the models.
class UserDirectory : public QObject
{
    Q_OBJECT

public:
    explicit UserDirectory(ApiClient *api, QObject *parent = nullptr);

    // Empty when the user is not known (yet).
    QString username(const QString &userId) const;
    // The address of the user's profile picture, or empty when the user has
    // not uploaded one (the server would send a generated default).
    QString avatarUrl(const QString &userId) const;

    // Fetches the ids not known yet, then calls done - also when the
    // request fails, in which case those users stay unknown.
    void resolve(const QStringList &userIds, std::function<void()> done);

    // Adds or updates one user from a user object of the REST API.
    void remember(const QJsonObject &user);

public slots:
    void clear();

private:
    QStringList unknown(const QStringList &userIds) const;
    void store(const ApiResponse &response);

    struct User
    {
        QString username;
        qint64 pictureUpdate = 0; // last_picture_update; > 0 = uploaded
    };

    ApiClient *m_api;
    QHash<QString, User> m_users;
};

#endif // FJORDTALK_USERDIRECTORY_H
