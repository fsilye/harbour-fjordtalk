// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ChannelMembersModel.h"
#include "core/UserDetails.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QHash>
#include <QJsonObject>
#include <QStringList>

#include <algorithm>

namespace {

const QString UsersByIdsPath = QStringLiteral("/api/v4/users/ids");

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

bool isAdmin(const QJsonObject &member)
{
    return member.value(QStringLiteral("scheme_admin")).toBool()
           || text(member, "roles").split(QLatin1Char(' ')).contains(
               QStringLiteral("channel_admin"));
}

} // namespace

ChannelMembersModel::ChannelMembersModel(ApiClient *api, UserDirectory *users, QObject *parent)
    : QAbstractListModel(parent)
    , m_api(api)
    , m_users(users)
{
}

int ChannelMembersModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_members.size();
}

QVariant ChannelMembersModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_members.size())
        return QVariant();
    const Member &member = m_members.at(index.row());
    switch (role) {
    case UserIdRole: return member.userId;
    case UsernameRole: return member.username;
    case FullNameRole: return member.fullName;
    case AvatarUrlRole: return member.avatarUrl;
    case AdminRole: return member.admin;
    case SectionRole: return member.admin ? tr("Administrators") : tr("Members");
    default: return QVariant();
    }
}

QHash<int, QByteArray> ChannelMembersModel::roleNames() const
{
    return {
        {UserIdRole, "userId"},
        {UsernameRole, "username"},
        {FullNameRole, "fullName"},
        {AvatarUrlRole, "avatarUrl"},
        {AdminRole, "admin"},
        {SectionRole, "section"},
    };
}

bool ChannelMembersModel::busy() const
{
    return m_busy;
}

void ChannelMembersModel::load(const QString &channelId)
{
    clear();
    m_channelId = channelId;
    setBusy(true);
    fetchPage(0, m_request);
}

void ChannelMembersModel::clear()
{
    ++m_request;
    m_channelId.clear();
    m_incoming.clear();
    setBusy(false);
    beginResetModel();
    m_members.clear();
    endResetModel();
    emit countChanged();
}

void ChannelMembersModel::fetchPage(int page, int request)
{
    const QString path = QStringLiteral("/api/v4/channels/%1/members?page=%2&per_page=%3")
                             .arg(m_channelId)
                             .arg(page)
                             .arg(PageSize);
    m_api->get(path, [this, page, request](const ApiResponse &response) {
        onMembersPage(response, page, request);
    });
}

void ChannelMembersModel::onMembersPage(const ApiResponse &response, int page, int request)
{
    if (request != m_request)
        return;
    if (!response.ok()) {
        setBusy(false);
        return;
    }
    const QJsonArray members = response.json.array();
    for (const QJsonValue &value : members) {
        Member member;
        member.userId = text(value.toObject(), "user_id");
        member.admin = isAdmin(value.toObject());
        m_incoming.append(member);
    }
    if (members.size() == PageSize && m_incoming.size() < MaxMembers)
        fetchPage(page + 1, request);
    else
        fetchUsers(request);
}

void ChannelMembersModel::fetchUsers(int request)
{
    QJsonArray ids;
    for (const Member &member : m_incoming)
        ids.append(member.userId);
    m_api->post(UsersByIdsPath, ids, [this, request](const ApiResponse &response) {
        onUsers(response, request);
    });
}

// Without the user names (the request failed) the members are left out:
// a list of ids would mean nothing to the user.
void ChannelMembersModel::onUsers(const ApiResponse &response, int request)
{
    if (request != m_request)
        return;
    QHash<QString, QJsonObject> users;
    for (const QJsonValue &value : response.json.array()) {
        const QJsonObject user = value.toObject();
        m_users->remember(user);
        users.insert(text(user, "id"), user);
    }
    QVector<Member> members;
    for (Member member : m_incoming) {
        const QJsonObject user = users.value(member.userId);
        if (user.isEmpty() || user.value(QStringLiteral("delete_at")).toDouble() != 0)
            continue;
        const QVariantMap details = userDetails(user);
        member.username = details.value(QStringLiteral("username")).toString();
        member.fullName = details.value(QStringLiteral("fullName")).toString();
        member.avatarUrl = m_users->avatarUrl(member.userId);
        members.append(member);
    }
    std::sort(members.begin(), members.end(), [](const Member &a, const Member &b) {
        if (a.admin != b.admin)
            return a.admin;
        return a.username.compare(b.username, Qt::CaseInsensitive) < 0;
    });
    m_incoming.clear();
    beginResetModel();
    m_members = members;
    endResetModel();
    emit countChanged();
    setBusy(false);
}

void ChannelMembersModel::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}
