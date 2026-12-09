// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "SkillsModel.h"
#include "core/Agent.h"
#include "network/ApiClient.h"

#include <QJsonObject>

#include <algorithm>
#include <iterator>

namespace {

const QString SkillsPath = Agents::PluginPath + QStringLiteral("/custom-prompts");
const int NotFound = 404; // a server without skills

QString renderPath(const QString &skillId)
{
    return SkillsPath + QLatin1Char('/') + skillId + QStringLiteral("/render");
}

} // namespace

SkillsModel::SkillsModel(ApiClient *api, QObject *parent)
    : QAbstractListModel(parent)
    , m_api(api)
{
}

int SkillsModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_shown.size();
}

QVariant SkillsModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_shown.size())
        return QVariant();
    const Skill &skill = m_shown.at(index.row());
    switch (role) {
    case IdRole: return skill.id;
    case NameRole: return skill.name;
    case DescriptionRole: return skill.description;
    case PinnedRole: return skill.pinned;
    case OwnRole: return skill.creatorId == m_userId;
    default: return QVariant();
    }
}

QHash<int, QByteArray> SkillsModel::roleNames() const
{
    return {
        {IdRole, "skillId"},
        {NameRole, "name"},
        {DescriptionRole, "description"},
        {PinnedRole, "pinned"},
        {OwnRole, "own"},
    };
}

bool SkillsModel::available() const
{
    return m_available;
}

bool SkillsModel::busy() const
{
    return m_busy;
}

QString SkillsModel::errorText() const
{
    return m_errorText;
}

QString SkillsModel::filter() const
{
    return m_filter;
}

void SkillsModel::setFilter(const QString &filter)
{
    if (filter == m_filter)
        return;
    m_filter = filter;
    emit filterChanged();
    show();
}

QVariantList SkillsModel::pinned() const
{
    QVariantList list;
    for (const Skill &skill : m_all) {
        if (skill.pinned)
            list.append(QVariantMap{{QStringLiteral("skillId"), skill.id},
                                    {QStringLiteral("name"), skill.name}});
    }
    return list;
}

bool SkillsModel::rendering() const
{
    return m_rendering;
}

void SkillsModel::setUserId(const QString &userId)
{
    ++m_generation;
    m_userId = userId;
    m_all.clear();
    cancelRender();
    setBusy(false);
    setErrorText(QString());
    setAvailable(false);
    show();
}

void SkillsModel::load()
{
    if (m_busy || m_userId.isEmpty())
        return;
    setBusy(true);
    const int generation = m_generation;
    m_api->get(SkillsPath, [this, generation](const ApiResponse &response) {
        if (generation == m_generation)
            onSkills(response, generation);
    });
}

void SkillsModel::onSkills(const ApiResponse &response, int generation)
{
    if (!response.ok()) {
        setBusy(false);
        if (response.status == NotFound)
            setAvailable(false);
        else
            setErrorText(tr("Could not load the skills: %1").arg(response.error.message));
        return;
    }
    const QJsonArray skills = response.json.array();
    m_api->get(SkillsPath + QStringLiteral("/pins"),
               [this, skills, generation](const ApiResponse &pins) {
                   if (generation == m_generation)
                       onPins(skills, pins);
               });
}

// Without the pins the skills are still there.
void SkillsModel::onPins(const QJsonArray &skills, const ApiResponse &response)
{
    setBusy(false);
    setErrorText(QString());
    setAvailable(true);
    const QVector<Skill> all = Skill::listFromJson(skills, response.json.array());
    if (all == m_all)
        return;
    m_all = all;
    show();
}

void SkillsModel::show()
{
    QVector<Skill> shown;
    std::copy_if(m_all.cbegin(), m_all.cend(), std::back_inserter(shown),
                 [this](const Skill &skill) { return skill.matches(m_filter); });
    beginResetModel();
    m_shown = shown;
    endResetModel();
    emit countChanged();
}

void SkillsModel::render(const QString &skillId, const QString &channelId,
                         const QString &agentId)
{
    const int ticket = ++m_render;
    setRendering(true);
    const QJsonObject body{{QStringLiteral("channel_id"), channelId},
                           {QStringLiteral("bot_id"), agentId}};
    m_api->post(renderPath(skillId), body, [this, ticket](const ApiResponse &response) {
        if (ticket == m_render)
            finishRender(response);
    });
}

void SkillsModel::finishRender(const ApiResponse &response)
{
    setRendering(false);
    const QString text = response.json.object().value(QStringLiteral("rendered")).toString();
    if (response.ok())
        emit rendered(text);
    else
        emit renderFailed(tr("Could not run the skill: %1").arg(response.error.message));
}

void SkillsModel::cancelRender()
{
    ++m_render;
    setRendering(false);
}

void SkillsModel::setAvailable(bool available)
{
    if (m_available == available)
        return;
    m_available = available;
    emit availableChanged();
}

void SkillsModel::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void SkillsModel::setRendering(bool rendering)
{
    if (m_rendering == rendering)
        return;
    m_rendering = rendering;
    emit renderingChanged();
}

void SkillsModel::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
