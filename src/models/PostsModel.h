// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_POSTSMODEL_H
#define FJORDTALK_POSTSMODEL_H

#include "core/Post.h"

#include <QAbstractListModel>
#include <QHash>
#include <QTimer>
#include <QVector>

class ApiClient;
class UserDirectory;
struct ApiResponse;

// The latest messages of one channel, newest first (row 0) - show it in a
// ListView with verticalLayoutDirection: ListView.BottomToTop. send() posts
// a new message and adds it at the bottom.
//
// For chat bubbles, consecutive messages by the same user on the same day,
// at most GroupGapMinutes apart, form a group: "groupStart" is its oldest
// message (shows the name), "groupEnd" its newest (shows the picture).
// "dayStart" marks the first message of a day (shows a date separator).
class PostsModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool sending READ sending NOTIFY sendingChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    // "kari is typing..." for the loaded channel (live, from SyncService).
    Q_PROPERTY(QString typingText READ typingText NOTIFY typingChanged)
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
        DayStartRole,
        GroupStartRole,
        GroupEndRole,
        FilesRole,
        RootIdRole,
        ReplyToRole,
        SnippetRole,
        ReactionsRole,
    };

    static constexpr int GroupGapMinutes = 10;
    // How long someone shows as typing after their last typing event.
    static constexpr int TypingSeconds = 6;

    PostsModel(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    bool sending() const;
    QString errorText() const;
    QString typingText() const;

    // Whose messages are "own" (shown highlighted).
    void setUserId(const QString &userId);

    Q_INVOKABLE void load(const QString &channelId);
    // Posts the message with the already uploaded files (see
    // AttachmentQueue); either may be empty, not both.
    // rootId: the post this replies to in a thread (its thread's first post).
    Q_INVOKABLE void send(const QString &message, const QStringList &fileIds = QStringList(),
                          const QString &rootId = QString());
    // The user's reaction with this emoji (short name) on the post: added
    // when missing; toggleReaction also takes it away when there.
    Q_INVOKABLE void addReaction(const QString &postId, const QString &emojiName);
    Q_INVOKABLE void toggleReaction(const QString &postId, const QString &emojiName);

public slots:
    void clear();
    // Live events (SyncService) of the active account; others' channels
    // are ignored.
    void applyPosted(const QJsonObject &post);
    void applyEdited(const QJsonObject &post);
    void applyDeleted(const QJsonObject &post);
    void applyReaction(const QJsonObject &reaction, bool added);
    void applyTyping(const QString &channelId, const QString &userId);

signals:
    void busyChanged();
    void sendingChanged();
    void errorTextChanged();
    void countChanged();
    void sent();
    // Someone else's post arrived live in the loaded channel.
    void received(const QString &channelId);
    void typingChanged();

private:
    void onPostsReply(const ApiResponse &response, int request);
    void onSendReply(const ApiResponse &response, int request);
    void showNewPost(const ApiResponse &response, int request);
    QVariantList filesFor(const Post &post) const;
    QVariantList reactionsFor(const Post &post) const;
    QString replyTo(const Post &post) const;
    int rowOfPost(const QString &postId) const;
    bool hasOwnReaction(int row, const QString &emojiName) const;
    void setOwnReaction(int row, const QString &emojiName, bool on);
    void sendReaction(const QString &postId, const QString &emojiName, bool on);
    void addNewest(const Post &post);
    QString author(const Post &post) const;
    // Row + 1 is the older neighbour, row - 1 the newer one.
    bool sameGroup(int row, int otherRow) const;
    bool dayStart(int row) const;
    void setPosts(QVector<Post> posts);
    void setBusy(bool busy);
    void setSending(bool sending);
    void setErrorText(const QString &text);
    void stopTyping(const QString &userId);
    void expireTyping();

    ApiClient *m_api;
    UserDirectory *m_users;
    QVector<Post> m_posts;
    QString m_channelId;
    QString m_userId;
    QString m_errorText;
    int m_request = 0; // replies for an earlier channel are ignored
    bool m_busy = false;
    bool m_sending = false;
    QHash<QString, qint64> m_typing; // user id -> when it stops showing (ms)
    QTimer m_typingTimer;
};

#endif // FJORDTALK_POSTSMODEL_H
