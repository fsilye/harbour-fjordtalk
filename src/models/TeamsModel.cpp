// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "TeamsModel.h"
#include "network/ApiClient.h"

#include <QJsonObject>

#include <algorithm>

namespace {

const QString TeamsPath = QStringLiteral("/api/v4/users/me/teams");

Team teamFromJson(const QJsonObject &object)
{
    Team team;
    team.id = object.value(QStringLiteral("id")).toString();
    team.name = object.value(QStringLiteral("name")).toString();
    team.displayName = object.value(QStringLiteral("display_name")).toString();
    team.description = object.value(QStringLiteral("description")).toString();
    return team;
}

QVector<Team> teamsFromJson(const QJsonArray &array)
{
    QVector<Team> teams;
    teams.reserve(array.size());
    for (const QJsonValue &value : array)
        teams.append(teamFromJson(value.toObject()));
    return teams;
}

bool byDisplayName(const Team &a, const Team &b)
{
    return QString::localeAwareCompare(a.displayName.toLower(), b.displayName.toLower()) < 0;
}

} // namespace

TeamsModel::TeamsModel(ApiClient *api, QObject *parent)
    : QAbstractListModel(parent)
    , m_api(api)
{
}

int TeamsModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_teams.size();
}

QVariant TeamsModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_teams.size())
        return QVariant();
    const Team &team = m_teams.at(index.row());
    switch (role) {
    case IdRole: return team.id;
    case NameRole: return team.name;
    case DisplayNameRole: return team.displayName;
    case DescriptionRole: return team.description;
    default: return QVariant();
    }
}

QHash<int, QByteArray> TeamsModel::roleNames() const
{
    return {
        {IdRole, "teamId"},
        {NameRole, "name"},
        {DisplayNameRole, "displayName"},
        {DescriptionRole, "description"},
    };
}

bool TeamsModel::busy() const
{
    return m_busy;
}

QString TeamsModel::errorText() const
{
    return m_errorText;
}

void TeamsModel::reload()
{
    if (m_busy)
        return;
    setBusy(true);
    setErrorText(QString());
    m_api->get(TeamsPath, [this](const ApiResponse &response) { onTeamsReply(response); });
}

void TeamsModel::clear()
{
    setTeams(QVector<Team>());
    setErrorText(QString());
}

void TeamsModel::onTeamsReply(const ApiResponse &response)
{
    setBusy(false);
    if (!response.ok()) {
        setErrorText(response.error.message);
        return;
    }
    QVector<Team> teams = teamsFromJson(response.json.array());
    std::sort(teams.begin(), teams.end(), byDisplayName);
    setTeams(teams);
}

void TeamsModel::setTeams(QVector<Team> teams)
{
    beginResetModel();
    m_teams = std::move(teams);
    endResetModel();
    emit countChanged();
}

void TeamsModel::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void TeamsModel::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
