// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "UserDirectory.h"
#include "ApiClient.h"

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
    return m_usernames.value(userId);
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
    m_usernames.clear();
}

QStringList UserDirectory::unknown(const QStringList &userIds) const
{
    QStringList ids;
    for (const QString &id : userIds) {
        if (!id.isEmpty() && !m_usernames.contains(id))
            ids.append(id);
    }
    ids.removeDuplicates();
    return ids;
}

void UserDirectory::store(const ApiResponse &response)
{
    if (!response.ok())
        return;
    for (const QJsonValue &value : response.json.array()) {
        const QJsonObject user = value.toObject();
        m_usernames.insert(user.value(QStringLiteral("id")).toString(),
                           user.value(QStringLiteral("username")).toString());
    }
}
