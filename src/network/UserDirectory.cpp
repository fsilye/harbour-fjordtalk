// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "UserDirectory.h"
#include "ApiClient.h"
#include "core/ServerUrl.h"

#include <QJsonArray>
#include <QJsonObject>

namespace {

const QString UsersByIdsPath = QStringLiteral("/api/v4/users/ids");

} // namespace

UserDirectory::UserDirectory(ApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
}

QString UserDirectory::username(const QString &userId) const
{
    return m_users.value(userId).username;
}

// The timestamp makes the address change when the picture does, so QML
// does not show a cached old picture.
QString UserDirectory::avatarUrl(const QString &userId) const
{
    const qint64 update = m_users.value(userId).pictureUpdate;
    if (update <= 0)
        return QString();
    const QString path = QStringLiteral("/api/v4/users/%1/image?_=%2").arg(userId).arg(update);
    return ServerUrl::endpoint(m_api->server(), path).toString();
}

void UserDirectory::resolve(const QStringList &userIds, std::function<void()> done)
{
    const QStringList ids = unknown(userIds);
    if (ids.isEmpty()) {
        done();
        return;
    }
    m_api->post(UsersByIdsPath, QJsonArray::fromStringList(ids),
                [this, done](const ApiResponse &response) {
                    store(response);
                    done();
                });
}

void UserDirectory::clear()
{
    m_users.clear();
}

QStringList UserDirectory::unknown(const QStringList &userIds) const
{
    QStringList ids;
    for (const QString &id : userIds) {
        if (!id.isEmpty() && !m_users.contains(id))
            ids.append(id);
    }
    ids.removeDuplicates();
    return ids;
}

void UserDirectory::store(const ApiResponse &response)
{
    if (!response.ok())
        return;
    for (const QJsonValue &value : response.json.array())
        remember(value.toObject());
}

void UserDirectory::remember(const QJsonObject &json)
{
    User user;
    user.username = json.value(QStringLiteral("username")).toString();
    user.pictureUpdate =
        static_cast<qint64>(json.value(QStringLiteral("last_picture_update")).toDouble());
    m_users.insert(json.value(QStringLiteral("id")).toString(), user);
}
