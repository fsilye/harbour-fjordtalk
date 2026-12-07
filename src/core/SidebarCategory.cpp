// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "SidebarCategory.h"

#include <algorithm>

namespace {

QString stringValue(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

QStringList stringList(const QJsonValue &value)
{
    QStringList list;
    for (const QJsonValue &item : value.toArray())
        list.append(item.toString());
    return list;
}

SidebarCategory::Type typeFromName(const QString &name)
{
    if (name == QLatin1String("favorites"))
        return SidebarCategory::Favorites;
    if (name == QLatin1String("channels"))
        return SidebarCategory::Channels;
    if (name == QLatin1String("direct_messages"))
        return SidebarCategory::DirectMessages;
    return SidebarCategory::Custom;
}

// "alpha", and "" for never chosen.
SidebarCategory::Sorting sortingFromName(const QString &name)
{
    if (name == QLatin1String("manual"))
        return SidebarCategory::Manual;
    return name == QLatin1String("recent") ? SidebarCategory::Recent : SidebarCategory::ByName;
}

SidebarCategory fromJson(const QJsonObject &object)
{
    SidebarCategory category;
    category.id = stringValue(object, "id");
    category.type = typeFromName(stringValue(object, "type"));
    category.name = stringValue(object, "display_name");
    category.sorting = sortingFromName(stringValue(object, "sorting"));
    category.collapsed = object.value(QStringLiteral("collapsed")).toBool();
    category.channelIds = stringList(object.value(QStringLiteral("channel_ids")));
    category.source = object;
    return category;
}

template <typename Predicate>
int indexWhere(const QVector<SidebarCategory> &categories, Predicate predicate)
{
    const auto it = std::find_if(categories.cbegin(), categories.cend(), predicate);
    return it == categories.cend() ? -1 : int(it - categories.cbegin());
}

} // namespace

QVector<SidebarCategory> SidebarCategory::listFromJson(const QJsonObject &object)
{
    QVector<SidebarCategory> categories;
    for (const QJsonValue &value : object.value(QStringLiteral("categories")).toArray())
        categories.append(fromJson(value.toObject()));
    const QStringList order = stringList(object.value(QStringLiteral("order")));
    std::stable_sort(categories.begin(), categories.end(),
                     [&order](const SidebarCategory &a, const SidebarCategory &b) {
                         return order.indexOf(a.id) < order.indexOf(b.id);
                     });
    return categories;
}

QJsonArray SidebarCategory::toJson(const QVector<SidebarCategory> &categories)
{
    QJsonArray array;
    for (const SidebarCategory &category : categories) {
        QJsonObject object = category.source;
        object.insert(QStringLiteral("collapsed"), category.collapsed);
        object.insert(QStringLiteral("channel_ids"),
                      QJsonArray::fromStringList(category.channelIds));
        array.append(object);
    }
    return array;
}

SidebarCategory::Type defaultCategory(bool direct)
{
    return direct ? SidebarCategory::DirectMessages : SidebarCategory::Channels;
}

int categoryOfType(const QVector<SidebarCategory> &categories, SidebarCategory::Type type)
{
    return indexWhere(categories, [type](const SidebarCategory &c) { return c.type == type; });
}

int categoryWithId(const QVector<SidebarCategory> &categories, const QString &id)
{
    return indexWhere(categories, [&id](const SidebarCategory &c) { return c.id == id; });
}

int categoryWithChannel(const QVector<SidebarCategory> &categories, const QString &channelId)
{
    return indexWhere(categories, [&channelId](const SidebarCategory &c) {
        return c.channelIds.contains(channelId);
    });
}

QVector<SidebarCategory> moveChannel(QVector<SidebarCategory> &categories,
                                     const QString &channelId, const QString &categoryId)
{
    QVector<SidebarCategory> changed;
    const int target = categoryWithId(categories, categoryId);
    if (target < 0 || categories.at(target).channelIds.contains(channelId))
        return changed;
    for (SidebarCategory &category : categories) {
        if (category.channelIds.removeAll(channelId) > 0)
            changed.append(category);
    }
    categories[target].channelIds.prepend(channelId);
    changed.append(categories.at(target));
    return changed;
}
