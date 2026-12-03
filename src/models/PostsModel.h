// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_POSTSMODEL_H
#define FJORDTALK_POSTSMODEL_H

#include "core/Post.h"

#include <QAbstractListModel>
#include <QVector>

class ApiClient;
class UserDirectory;
struct ApiResponse;

// The latest messages of one channel, newest first (row 0) - show it in a
// ListView with verticalLayoutDirection: ListView.BottomToTop. send() posts
// a new message and adds it at the bottom.
class PostsModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool sending READ sending NOTIFY sendingChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        AuthorRole,
        HtmlRole,
        CreatedAtRole,
        OwnRole,
        SystemRole,
        AvatarUrlRole,
    };

    PostsModel(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    bool sending() const;
    QString errorText() const;

    // Whose messages are "own" (shown highlighted).
    void setUserId(const QString &userId);

    Q_INVOKABLE void load(const QString &channelId);
    Q_INVOKABLE void send(const QString &message);
    // The message as it will be shown: Markdown turned into StyledText.
    Q_INVOKABLE QString render(const QString &markdown) const;

public slots:
    void clear();

signals:
    void busyChanged();
    void sendingChanged();
    void errorTextChanged();
    void countChanged();
    void sent();

private:
    void onPostsReply(const ApiResponse &response, int request);
    void onSendReply(const ApiResponse &response, int request);
    void addNewest(const Post &post);
    QString author(const Post &post) const;
    void setPosts(QVector<Post> posts);
    void setBusy(bool busy);
    void setSending(bool sending);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    UserDirectory *m_users;
    QVector<Post> m_posts;
    QString m_channelId;
    QString m_userId;
    QString m_errorText;
    int m_request = 0; // replies for an earlier channel are ignored
    bool m_busy = false;
    bool m_sending = false;
};

#endif // FJORDTALK_POSTSMODEL_H
