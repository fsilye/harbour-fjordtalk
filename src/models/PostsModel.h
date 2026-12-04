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
    // Files from sendFiles() are being uploaded.
    Q_PROPERTY(bool uploading READ uploading NOTIFY uploadingChanged)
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
        DayStartRole,
        GroupStartRole,
        GroupEndRole,
        FilesRole,
    };

    static constexpr int GroupGapMinutes = 10;
    // Mattermost attaches at most 10 files to one post.
    static constexpr int MaxFilesPerPost = 10;

    PostsModel(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    bool sending() const;
    bool uploading() const;
    QString errorText() const;

    // Whose messages are "own" (shown highlighted).
    void setUserId(const QString &userId);

    Q_INVOKABLE void load(const QString &channelId);
    Q_INVOKABLE void send(const QString &message);
    // Uploads the files (local paths or file:// URLs) and posts them, in
    // posts of up to MaxFilesPerPost files.
    Q_INVOKABLE void sendFiles(const QStringList &files);
    // The message as it will be shown: Markdown turned into StyledText.
    Q_INVOKABLE QString render(const QString &markdown) const;

public slots:
    void clear();

signals:
    void busyChanged();
    void sendingChanged();
    void uploadingChanged();
    void errorTextChanged();
    void countChanged();
    void sent();

private:
    void onPostsReply(const ApiResponse &response, int request);
    void onSendReply(const ApiResponse &response, int request);
    void uploadNext(QStringList remaining, QStringList fileIds, int request);
    void postFiles(const QStringList &fileIds, int request);
    void showNewPost(const ApiResponse &response, int request);
    QVariantList filesFor(const Post &post) const;
    void setUploading(bool uploading);
    void addNewest(const Post &post);
    QString author(const Post &post) const;
    // Row + 1 is the older neighbour, row - 1 the newer one.
    bool sameGroup(int row, int otherRow) const;
    bool dayStart(int row) const;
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
    bool m_uploading = false;
};

#endif // FJORDTALK_POSTSMODEL_H
