// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_USERDIRECTORY_H
#define FJORDTALK_USERDIRECTORY_H

#include <QHash>
#include <QObject>
#include <QStringList>

#include <functional>

class ApiClient;
struct ApiResponse;

// Usernames by user id, fetched in bulk with POST /api/v4/users/ids and
// kept until clear() (on login and logout). Shared by the models.
class UserDirectory : public QObject
{
    Q_OBJECT

public:
    explicit UserDirectory(ApiClient *api, QObject *parent = nullptr);

    // Empty when the user is not known (yet).
    QString username(const QString &userId) const;

    // Fetches the ids not known yet, then calls done - also when the
    // request fails, in which case those users stay unknown.
    void resolve(const QStringList &userIds, std::function<void()> done);

public slots:
    void clear();

private:
    QStringList unknown(const QStringList &userIds) const;
    void store(const ApiResponse &response);

    ApiClient *m_api;
    QHash<QString, QString> m_usernames;
};

#endif // FJORDTALK_USERDIRECTORY_H
