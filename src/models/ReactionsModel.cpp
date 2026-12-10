// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ReactionsModel.h"
#include "core/EmojiData.h"
#include "core/UserDetails.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QHash>
#include <QJsonArray>

#include <algorithm>

namespace {

const QString UsersByIdsPath = QStringLiteral("/api/v4/users/ids");

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

} // namespace

ReactionsModel::ReactionsModel(ApiClient *api, UserDirectory *users, QObject *parent)
    : QAbstractListModel(parent)
    , m_api(api)
    , m_users(users)
{
}

int ReactionsModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_shown.size();
}

QVariant ReactionsModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_shown.size())
        return QVariant();
    const Reaction &reaction = m_shown.at(index.row());
    switch (role) {
    case UserIdRole: return reaction.userId;
    case UsernameRole: return reaction.username;
    case FullNameRole: return reaction.fullName;
    case AvatarUrlRole: return reaction.avatarUrl;
    case EmojiNameRole: return reaction.emojiName;
    case EmojiUrlRole: return EmojiData::instance().imageUrlForName(reaction.emojiName);
    default: return QVariant();
    }
}

QHash<int, QByteArray> ReactionsModel::roleNames() const
{
    return {
        {UserIdRole, "userId"},
        {UsernameRole, "username"},
        {FullNameRole, "fullName"},
        {AvatarUrlRole, "avatarUrl"},
        {EmojiNameRole, "emojiName"},
        {EmojiUrlRole, "emojiUrl"},
    };
}

bool ReactionsModel::busy() const
{
    return m_busy;
}

QString ReactionsModel::errorText() const
{
    return m_errorText;
}

int ReactionsModel::total() const
{
    return m_all.size();
}

// [{ name, imageUrl, count }] in the order the emojis were first used.
QVariantList ReactionsModel::emojis() const
{
    QHash<QString, int> counts;
    for (const Reaction &reaction : m_all)
        counts[reaction.emojiName] += 1;
    QVariantList list;
    for (const QString &name : m_order) {
        if (counts.value(name) > 0)
            list.append(QVariantMap{{QStringLiteral("name"), name},
                                    {QStringLiteral("count"), counts.value(name)},
                                    {QStringLiteral("imageUrl"),
                                     EmojiData::instance().imageUrlForName(name)}});
    }
    return list;
}

QString ReactionsModel::filter() const
{
    return m_filter;
}

void ReactionsModel::setFilter(const QString &emojiName)
{
    if (m_filter == emojiName)
        return;
    m_filter = emojiName;
    emit filterChanged();
    showFiltered();
}

void ReactionsModel::load(const QVariantList &reactions)
{
    clear();
    const int request = m_request;
    QJsonArray ids;
    for (const QVariant &value : reactions) {
        const QVariantMap map = value.toMap();
        Reaction reaction;
        reaction.emojiName = map.value(QStringLiteral("emojiName")).toString();
        reaction.userId = map.value(QStringLiteral("userId")).toString();
        if (!m_order.contains(reaction.emojiName))
            m_order.append(reaction.emojiName);
        if (!ids.contains(reaction.userId))
            ids.append(reaction.userId);
        m_all.append(reaction);
    }
    if (m_all.isEmpty())
        return;
    setBusy(true);
    m_api->post(UsersByIdsPath, ids, [this, request](const ApiResponse &response) {
        onUsers(response, request);
    });
}

// Without the server's answer, the usernames UserDirectory already knows.
void ReactionsModel::onUsers(const ApiResponse &response, int request)
{
    if (request != m_request)
        return;
    setBusy(false);
    QHash<QString, QJsonObject> users;
    if (response.ok()) {
        for (const QJsonValue &value : response.json.array()) {
            const QJsonObject user = value.toObject();
            m_users->remember(user);
            users.insert(text(user, "id"), user);
        }
    } else {
        setErrorText(tr("Could not load who reacted: %1").arg(response.error.message));
    }
    fillIn(users);
    sortByEmoji();
    emit emojisChanged();
    showFiltered();
}

// Reactions of people whose name is not known are left out.
void ReactionsModel::fillIn(const QHash<QString, QJsonObject> &users)
{
    QVector<Reaction> known;
    for (Reaction reaction : m_all) {
        const QVariantMap details = userDetails(users.value(reaction.userId));
        reaction.username = details.value(QStringLiteral("username")).toString();
        if (reaction.username.isEmpty())
            reaction.username = m_users->username(reaction.userId);
        reaction.fullName = details.value(QStringLiteral("fullName")).toString();
        reaction.avatarUrl = m_users->avatarUrl(reaction.userId);
        if (!reaction.username.isEmpty())
            known.append(reaction);
    }
    m_all = known;
}

// Emoji by emoji; within one, oldest first (the order they came in).
void ReactionsModel::sortByEmoji()
{
    std::stable_sort(m_all.begin(), m_all.end(), [this](const Reaction &a, const Reaction &b) {
        return m_order.indexOf(a.emojiName) < m_order.indexOf(b.emojiName);
    });
}

void ReactionsModel::showFiltered()
{
    QVector<Reaction> shown;
    for (const Reaction &reaction : m_all) {
        if (m_filter.isEmpty() || reaction.emojiName == m_filter)
            shown.append(reaction);
    }
    beginResetModel();
    m_shown = shown;
    endResetModel();
    emit countChanged();
}

void ReactionsModel::clear()
{
    ++m_request;
    m_all.clear();
    m_order.clear();
    setFilter(QString());
    setErrorText(QString());
    setBusy(false);
    emit emojisChanged();
    showFiltered();
}

void ReactionsModel::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void ReactionsModel::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
