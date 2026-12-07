// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_SAVEDMESSAGESMODEL_H
#define FJORDTALK_SAVEDMESSAGESMODEL_H

#include "core/Channel.h"
#include "core/Post.h"

#include <QAbstractListModel>
#include <QHash>
#include <QSet>
#include <QVector>

class ApiClient;
class UserDirectory;
struct ApiResponse;

// The messages the user has saved on the active server, newest first, with
// the chat each is in, for SavedMessagesPage. They come from
// /users/me/posts/flagged (PageSize at a time, at most MaxPages pages), the
// chats from /users/me/channels; one that is missing there (archived, or an
// old server) is asked for by itself. From load() to clear() the list
// follows what the user does in a chat opened from it (SavedPosts,
// PostsModel; connected in main.cpp).
// QML: "savedMessages".
class SavedMessagesModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        PostIdRole = Qt::UserRole + 1,
        PostAtRole, // ms since the epoch, for ChatPage
        AuthorRole,
        HtmlRole,
        SnippetRole,
        FileNamesRole,
        CreatedAtRole,
        ChannelIdRole,
        ChannelNameRole,
        ChannelTypeRole,
    };

    static constexpr int PageSize = 200;
    static constexpr int MaxPages = 5;

    SavedMessagesModel(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString errorText() const;

    // Needed to name direct messages after the other user.
    void setUserId(const QString &userId);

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

signals:
    void busyChanged();
    void errorTextChanged();
    void countChanged();

private:
    void fetchPage(int page, QVector<Post> posts, int request);
    void onPage(const ApiResponse &response, int page, QVector<Post> posts, int request);
    void fetchChannels(const QVector<Post> &posts, int request);
    void fetchMissing(const QVector<Post> &posts, int request);
    void resolveNames(const QVector<Post> &posts, int request);
    void show(QVector<Post> posts);
    QStringList missingChannels(const QVector<Post> &posts) const;
    QString channelName(const Channel &channel) const;
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    UserDirectory *m_users;
    QVector<Post> m_posts;
    QHash<QString, Channel> m_channels;
    QSet<QString> m_removed; // since load() was first called
    QString m_userId;
    QString m_errorText;
    int m_request = 0; // answers to an earlier load() are ignored
    bool m_busy = false;
    bool m_inUse = false;
};

#endif // FJORDTALK_SAVEDMESSAGESMODEL_H
