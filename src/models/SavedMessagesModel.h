// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_SAVEDMESSAGESMODEL_H
#define FJORDTALK_SAVEDMESSAGESMODEL_H

#include "MessageListModel.h"

#include <QSet>

struct ApiResponse;

// The messages the user has saved on the active server, newest first, with
// the chat each is in, for SavedMessagesPage. They come from
// /users/me/posts/flagged (PageSize at a time, at most MaxPages pages); the
// chats and names as MessageListModel finds them. From load() to clear()
// the list follows what the user does in a chat opened from it (SavedPosts,
// PostsModel; connected in main.cpp).
// QML: "savedMessages".
class SavedMessagesModel : public MessageListModel
{
    Q_OBJECT

public:
    static constexpr int PageSize = 200;
    static constexpr int MaxPages = 5;

    SavedMessagesModel(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    void setUserId(const QString &userId) override;

    // The list stays as it is until the answer is there.
    Q_INVOKABLE void load();

public slots:
    void clear();
    // No longer saved. It stays away when an answer from before that comes.
    void remove(const QString &postId);
    // Saved just now, or again.
    void add(const QString &postId);
    // A message changed; does nothing unless the list is in use.
    void update();

private:
    void fetchPage(int page, QVector<Post> posts, int request);
    void onPage(const ApiResponse &response, int page, QVector<Post> posts, int request);
    void show(QVector<Post> posts);

    QSet<QString> m_removed; // since load() was first called
    bool m_inUse = false;
};

#endif // FJORDTALK_SAVEDMESSAGESMODEL_H
