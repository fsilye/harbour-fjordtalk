// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_MESSAGELISTMODEL_H
#define FJORDTALK_MESSAGELISTMODEL_H

#include "core/Channel.h"
#include "core/Post.h"

#include <QAbstractListModel>
#include <QHash>
#include <QVector>

#include <functional>

class ApiClient;
class UserDirectory;

// A list of messages from many chats, each with the chat it is in: the base
// of SavedMessagesModel and SearchModel. find() gets what the rows need: the
// chats from /users/me/channels (one that is missing there, archived or on
// an old server, is asked for by itself) and the names of the authors and
// of the other person in direct messages.
class MessageListModel : public QAbstractListModel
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

    MessageListModel(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString errorText() const;

    // Needed to name direct messages after the other user.
    virtual void setUserId(const QString &userId);

signals:
    void busyChanged();
    void errorTextChanged();
    void countChanged();

protected:
    // Calls done once the chats and names of posts are known, unless
    // request is no longer m_request.
    void find(const QVector<Post> &posts, int request, std::function<void()> done);
    void forgetChannels();
    const QVector<Post> &posts() const;
    void setPosts(const QVector<Post> &posts);
    void appendPosts(const QVector<Post> &posts);
    void removeRow(int row);
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    UserDirectory *m_users;
    int m_request = 0; // answers to an earlier request are ignored

private:
    void fetchMissing(const QVector<Post> &posts, int request, std::function<void()> done);
    void resolveNames(const QVector<Post> &posts, int request, std::function<void()> done);
    QStringList missingChannels(const QVector<Post> &posts) const;
    QString channelName(const Channel &channel) const;

    QVector<Post> m_posts;
    QHash<QString, Channel> m_channels;
    QString m_userId;
    QString m_errorText;
    bool m_busy = false;
};

#endif // FJORDTALK_MESSAGELISTMODEL_H
