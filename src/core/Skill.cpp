// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Skill.h"

#include <QJsonObject>

#include <algorithm>

namespace {

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

Skill fromJson(const QJsonObject &object, const QSet<QString> &pins)
{
    Skill skill;
    skill.id = text(object, "id");
    skill.name = text(object, "name");
    skill.description = text(object, "description");
    skill.creatorId = text(object, "creator_id");
    skill.shared = object.value(QStringLiteral("is_shared")).toBool();
    skill.pinned = pins.contains(skill.id);
    return skill;
}

} // namespace

bool Skill::operator==(const Skill &other) const
{
    return id == other.id && name == other.name && description == other.description
           && creatorId == other.creatorId && shared == other.shared && pinned == other.pinned;
}

bool Skill::matches(const QString &filter) const
{
    return name.contains(filter, Qt::CaseInsensitive)
           || description.contains(filter, Qt::CaseInsensitive);
}

QVector<Skill> Skill::listFromJson(const QJsonArray &skills, const QJsonArray &pins)
{
    QSet<QString> pinned;
    for (const QJsonValue &id : pins)
        pinned.insert(id.toString());
    QVector<Skill> list;
    for (const QJsonValue &value : skills) {
        const QJsonObject object = value.toObject();
        const Skill skill = fromJson(object, pinned);
        if (!skill.id.isEmpty() && object.value(QStringLiteral("deleted_at")).toDouble() == 0)
            list.append(skill);
    }
    std::stable_sort(list.begin(), list.end(),
                     [](const Skill &a, const Skill &b) { return a.pinned && !b.pinned; });
    return list;
}
