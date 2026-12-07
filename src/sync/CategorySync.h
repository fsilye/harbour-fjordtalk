// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CATEGORYSYNC_H
#define FJORDTALK_CATEGORYSYNC_H

#include "core/SidebarCategory.h"

#include <QObject>
#include <QVariantList>

#include <functional>

class ApiClient;
struct ApiResponse;
struct Channel;

// The categories of the chat list of one team - Favorites, the user's own,
// Channels and Direct messages - the same on all of the user's devices.
//
// A change shows at once. Saving a category replaces its whole list of
// chats, so each change is made again on categories just fetched, one after
// the other: what another device did meanwhile stays. When it cannot be
// saved it is taken back, and failed() tells why.
// QML: "chatCategories".
class CategorySync : public QObject
{
    Q_OBJECT

public:
    explicit CategorySync(ApiClient *api, QObject *parent = nullptr);

    // For a new user: forgets everything.
    void reset();
    // Done is called whatever the result; without an answer the categories
    // stay as they were (none for a new team).
    void fetch(const QString &teamId, std::function<void()> done);
    // Puts each chat in its category (Channel::place and so on).
    void applyTo(QVector<Channel> &channels) const;

    QString name(const QString &categoryId) const;
    void toggleCollapsed(const QString &categoryId);

    Q_INVOKABLE bool isFavorite(const QString &channelId) const;
    // Without categories (an old server) nothing can be changed.
    Q_INVOKABLE bool available() const;
    Q_INVOKABLE void toggleFavorite(const QString &channelId, bool direct);
    // Where the chat can be moved to: [{ id, name, current }].
    Q_INVOKABLE QVariantList choices(const QString &channelId, bool direct) const;
    Q_INVOKABLE void move(const QString &channelId, const QString &categoryId);

signals:
    // Changed here; a fetch() does not emit it.
    void changed();
    void failed(const QString &message);

private:
    // Makes a change and returns the categories to save.
    using Edit = std::function<QVector<SidebarCategory>(QVector<SidebarCategory> &)>;

    void edit(const Edit &edit);
    void saveNext();
    void save(const ApiResponse &response);
    void finishSave(const ApiResponse &response, const QVector<SidebarCategory> &categories);
    void giveUp(const QString &message);
    void take(const QVector<SidebarCategory> &categories);

    ApiClient *m_api;
    QVector<SidebarCategory> m_categories;
    QVector<SidebarCategory> m_confirmed; // as the server has them
    QVector<Edit> m_edits;                // waiting; the first is being saved
    QString m_teamId;
    int m_generation = 0; // answers for an earlier team or user are ignored
    int m_revision = 0;   // a fetch() older than a save is ignored
};

#endif // FJORDTALK_CATEGORYSYNC_H
