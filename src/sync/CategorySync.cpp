// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "CategorySync.h"
#include "core/Channel.h"
#include "network/ApiClient.h"

#include <QVariantMap>

namespace {

QString categoriesPath(const QString &teamId)
{
    return QStringLiteral("/api/v4/users/me/teams/%1/channels/categories").arg(teamId);
}

} // namespace

CategorySync::CategorySync(ApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
}

void CategorySync::reset()
{
    ++m_generation;
    m_edits.clear();
    m_categories.clear();
    m_confirmed.clear();
    m_teamId.clear();
}

void CategorySync::fetch(const QString &teamId, std::function<void()> done)
{
    if (teamId != m_teamId) {
        reset();
        m_teamId = teamId;
    }
    const int generation = m_generation;
    const int revision = m_revision;
    m_api->get(categoriesPath(teamId), [this, done, generation, revision](const ApiResponse &r) {
        if (generation == m_generation && revision == m_revision && r.ok())
            take(SidebarCategory::listFromJson(r.json.object()));
        done();
    });
}

void CategorySync::applyTo(QVector<Channel> &channels) const
{
    for (Channel &channel : channels) {
        int place = categoryWithChannel(m_categories, channel.id);
        if (place < 0)
            place = categoryOfType(m_categories, defaultCategory(channel.isDirect()));
        channel.setPlace(place, place < 0 ? SidebarCategory() : m_categories.at(place));
    }
}

QString CategorySync::name(const QString &categoryId) const
{
    const int index = categoryWithId(m_categories, categoryId);
    if (index < 0)
        return QString();
    const SidebarCategory &category = m_categories.at(index);
    switch (category.type) {
    case SidebarCategory::Favorites: return tr("Favorites");
    case SidebarCategory::Channels: return tr("Channels");
    case SidebarCategory::DirectMessages: return tr("Direct messages");
    case SidebarCategory::Custom: break;
    }
    return category.name;
}

void CategorySync::toggleCollapsed(const QString &categoryId)
{
    const int index = categoryWithId(m_categories, categoryId);
    if (index < 0)
        return;
    const bool collapsed = !m_categories.at(index).collapsed;
    edit([categoryId, collapsed](QVector<SidebarCategory> &categories) {
        const int index = categoryWithId(categories, categoryId);
        if (index < 0 || categories.at(index).collapsed == collapsed)
            return QVector<SidebarCategory>();
        categories[index].collapsed = collapsed;
        return QVector<SidebarCategory>{categories.at(index)};
    });
}

bool CategorySync::isFavorite(const QString &channelId) const
{
    const int index = categoryWithChannel(m_categories, channelId);
    return index >= 0 && m_categories.at(index).type == SidebarCategory::Favorites;
}

bool CategorySync::available() const
{
    return !m_categories.isEmpty();
}

void CategorySync::toggleFavorite(const QString &channelId, bool direct)
{
    const int target = categoryOfType(m_categories, isFavorite(channelId)
                                                        ? defaultCategory(direct)
                                                        : SidebarCategory::Favorites);
    if (target >= 0)
        move(channelId, m_categories.at(target).id);
}

QVariantList CategorySync::choices(const QString &channelId, bool direct) const
{
    QVariantList list;
    int current = categoryWithChannel(m_categories, channelId);
    if (current < 0)
        current = categoryOfType(m_categories, defaultCategory(direct));
    for (int i = 0; i < m_categories.size(); ++i) {
        const SidebarCategory &category = m_categories.at(i);
        if (category.type == defaultCategory(!direct)) // not for this kind of chat
            continue;
        list.append(QVariantMap{{QStringLiteral("id"), category.id},
                                {QStringLiteral("name"), name(category.id)},
                                {QStringLiteral("current"), i == current}});
    }
    return list;
}

void CategorySync::move(const QString &channelId, const QString &categoryId)
{
    edit([channelId, categoryId](QVector<SidebarCategory> &categories) {
        return moveChannel(categories, channelId, categoryId);
    });
}

void CategorySync::edit(const Edit &edit)
{
    if (edit(m_categories).isEmpty())
        return;
    m_edits.append(edit);
    emit changed();
    if (m_edits.size() == 1)
        saveNext();
}

void CategorySync::saveNext()
{
    const int generation = m_generation;
    m_api->get(categoriesPath(m_teamId), [this, generation](const ApiResponse &response) {
        if (generation == m_generation)
            save(response);
    });
}

void CategorySync::save(const ApiResponse &response)
{
    if (!response.ok()) {
        giveUp(response.error.message);
        return;
    }
    QVector<SidebarCategory> categories = SidebarCategory::listFromJson(response.json.object());
    const QVector<SidebarCategory> touched = m_edits.first()(categories);
    if (touched.isEmpty()) { // done already, or the category is gone
        finishSave(response, categories);
        return;
    }
    const int generation = m_generation;
    m_api->put(categoriesPath(m_teamId), SidebarCategory::toJson(touched),
               [this, generation, categories](const ApiResponse &saved) {
                   if (generation == m_generation)
                       finishSave(saved, categories);
               });
}

void CategorySync::finishSave(const ApiResponse &response,
                              const QVector<SidebarCategory> &categories)
{
    if (!response.ok()) {
        giveUp(response.error.message);
        return;
    }
    ++m_revision;
    m_edits.removeFirst();
    take(categories);
    emit changed();
    if (!m_edits.isEmpty())
        saveNext();
}

void CategorySync::giveUp(const QString &message)
{
    ++m_revision;
    m_edits.clear();
    take(m_confirmed);
    emit changed();
    emit failed(message);
}

// The server's categories, with the changes still to be saved on top.
void CategorySync::take(const QVector<SidebarCategory> &categories)
{
    m_confirmed = categories;
    m_categories = categories;
    for (const Edit &edit : m_edits)
        edit(m_categories);
}
