// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "PeopleSearch.h"
#include "core/UserDetails.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QJsonObject>
#include <QUrl>

#include <algorithm>

namespace {

const QString SearchPath = QStringLiteral("/api/v4/users/search");

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

QString teamPath(const QString &teamId)
{
    return QStringLiteral("/api/v4/users?in_team=%1&active=true&page=0&per_page=%2")
        .arg(QString::fromLatin1(QUrl::toPercentEncoding(teamId)))
        .arg(PeopleSearch::PageSize);
}

} // namespace

PeopleSearch::PeopleSearch(ApiClient *api, UserDirectory *users, QObject *parent)
    : QAbstractListModel(parent)
    , m_api(api)
    , m_users(users)
{
}

int PeopleSearch::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant PeopleSearch::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size())
        return QVariant();
    const Person &person = m_rows.at(index.row());
    switch (role) {
    case UserIdRole: return person.userId;
    case UsernameRole: return person.username;
    case FullNameRole: return person.fullName;
    case AvatarUrlRole: return person.avatarUrl;
    case BotRole: return person.bot;
    case ChosenRole: return chosenRow(person.userId) >= 0;
    default: return QVariant();
    }
}

QHash<int, QByteArray> PeopleSearch::roleNames() const
{
    return {{UserIdRole, "userId"},       {UsernameRole, "username"},
            {FullNameRole, "fullName"},   {AvatarUrlRole, "avatarUrl"},
            {BotRole, "bot"},             {ChosenRole, "chosen"}};
}

bool PeopleSearch::busy() const
{
    return m_busy;
}

QString PeopleSearch::errorText() const
{
    return m_errorText;
}

int PeopleSearch::chosenCount() const
{
    return m_chosen.size();
}

QStringList PeopleSearch::chosenIds() const
{
    QStringList ids;
    for (const Person &person : m_chosen)
        ids.append(person.userId);
    return ids;
}

void PeopleSearch::setUserId(const QString &userId)
{
    m_userId = userId;
    clear();
}

void PeopleSearch::search(const QString &words, const QString &teamId)
{
    const int request = ++m_request;
    setBusy(true);
    auto handler = [this, request](const ApiResponse &response) { onFound(response, request); };
    const QString term = words.trimmed();
    if (term.isEmpty())
        m_api->get(teamPath(teamId), handler);
    else
        m_api->post(SearchPath, QJsonObject{{QStringLiteral("term"), term},
                                            {QStringLiteral("allow_inactive"), false},
                                            {QStringLiteral("limit"), PageSize}},
                    handler);
}

bool PeopleSearch::toggle(const QString &userId)
{
    const int row = chosenRow(userId);
    if (row >= 0) {
        m_chosen.removeAt(row);
    } else {
        const auto it = std::find_if(m_rows.cbegin(), m_rows.cend(),
                                     [&userId](const Person &p) { return p.userId == userId; });
        if (it == m_rows.cend() || m_chosen.size() >= MaxChosen)
            return false;
        m_chosen.append(*it);
    }
    show();
    emit chosenChanged();
    return true;
}

void PeopleSearch::clear()
{
    ++m_request;
    m_found.clear();
    m_chosen.clear();
    show();
    setBusy(false);
    setErrorText(QString());
    emit chosenChanged();
}

void PeopleSearch::onFound(const ApiResponse &response, int request)
{
    if (request != m_request)
        return;
    setBusy(false);
    if (!response.ok()) {
        setErrorText(response.error.message);
        return;
    }
    setErrorText(QString());
    m_found.clear();
    for (const QJsonValue &value : response.json.array()) {
        if (wanted(value.toObject()))
            m_found.append(personFrom(value.toObject()));
    }
    show();
}

// Not the user, not deactivated, not on another server (shared channels).
bool PeopleSearch::wanted(const QJsonObject &user) const
{
    return text(user, "id") != m_userId
           && user.value(QStringLiteral("delete_at")).toDouble() == 0
           && text(user, "remote_id").isEmpty();
}

PeopleSearch::Person PeopleSearch::personFrom(const QJsonObject &user)
{
    m_users->remember(user);
    Person person;
    person.userId = text(user, "id");
    person.username = text(user, "username");
    person.fullName = userDetails(user).value(QStringLiteral("fullName")).toString();
    person.avatarUrl = m_users->avatarUrl(person.userId);
    person.bot = user.value(QStringLiteral("is_bot")).toBool();
    return person;
}

void PeopleSearch::show()
{
    beginResetModel();
    m_rows = m_chosen;
    for (const Person &person : m_found) {
        if (chosenRow(person.userId) < 0)
            m_rows.append(person);
    }
    endResetModel();
    emit countChanged();
}

int PeopleSearch::chosenRow(const QString &userId) const
{
    for (int row = 0; row < m_chosen.size(); ++row) {
        if (m_chosen.at(row).userId == userId)
            return row;
    }
    return -1;
}

void PeopleSearch::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void PeopleSearch::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
