// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// A category of the user's chat list in one team, as returned by
// /api/v4/users/me/teams/{id}/channels/categories. How chats move between
// them follows app/actions/remote/category.ts of Mattermost Mobile
// (Copyright (c) 2015-present Mattermost, Inc., Apache-2.0).

#ifndef FJORDTALK_SIDEBARCATEGORY_H
#define FJORDTALK_SIDEBARCATEGORY_H

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVector>

struct SidebarCategory
{
    // Every team has one each of the first three; the user makes the rest.
    enum Type { Favorites, Channels, DirectMessages, Custom };
    enum Sorting { ByName, Manual, Recent };

    QString id;
    Type type = Custom;
    QString name; // the user's own; of no use for the first three types
    Sorting sorting = ByName;
    bool collapsed = false;
    QStringList channelIds;
    QJsonObject source; // as received; saving a category replaces all of it

    // {categories, order} in the user's order.
    static QVector<SidebarCategory> listFromJson(const QJsonObject &object);
    static QJsonArray toJson(const QVector<SidebarCategory> &categories);
};

// The built-in category a chat belongs to when it is in no other.
SidebarCategory::Type defaultCategory(bool direct);

int categoryOfType(const QVector<SidebarCategory> &categories, SidebarCategory::Type type);
int categoryWithId(const QVector<SidebarCategory> &categories, const QString &id);
int categoryWithChannel(const QVector<SidebarCategory> &categories, const QString &channelId);

// Puts the chat first in the category and takes it out of the others.
// Returns the changed categories, which must be saved together; none when
// the category does not exist or has the chat already.
QVector<SidebarCategory> moveChannel(QVector<SidebarCategory> &categories,
                                     const QString &channelId, const QString &categoryId);

#endif // FJORDTALK_SIDEBARCATEGORY_H
