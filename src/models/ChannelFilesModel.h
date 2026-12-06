// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CHANNELFILESMODEL_H
#define FJORDTALK_CHANNELFILESMODEL_H

#include <QAbstractListModel>
#include <QDateTime>
#include <QVector>

class ApiClient;
class UserDirectory;
struct ApiResponse;

// The files shared in one chat, newest first, for the Shared files list of
// ChannelInfoPage. They are collected from the chat's messages
// (/channels/{id}/posts, PageSize at a time, at most MaxPages pages) and
// capped at MaxFiles. Each row has the file's name and "kind" (see
// PostFile::kind, for its icon), who shared it and when, and the message
// it came with (postId, postAt in ms) to show it in the chat.
// QML: "channelFiles".
class ChannelFilesModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        FileIdRole = Qt::UserRole + 1,
        NameRole,
        KindRole,
        AuthorRole,
        CreatedAtRole,
        PostIdRole,
        PostAtRole,
    };

    static constexpr int PageSize = 200;
    static constexpr int MaxPages = 5;
    static constexpr int MaxFiles = 100;

    ChannelFilesModel(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;

    Q_INVOKABLE void load(const QString &channelId);

public slots:
    void clear();

signals:
    void busyChanged();
    void countChanged();

private:
    struct SharedFile
    {
        QString id;
        QString name;
        QString kind;
        QString userId;
        QString postId;
        QDateTime createdAt;
    };

    void fetchPage(int page, int request);
    void onPage(const ApiResponse &response, int page, int request);
    void show(int request);
    void setBusy(bool busy);

    ApiClient *m_api;
    UserDirectory *m_users;
    QString m_channelId;
    QVector<SharedFile> m_files;    // shown
    QVector<SharedFile> m_incoming; // being collected
    int m_request = 0;              // replies for an earlier chat are ignored
    bool m_busy = false;
};

#endif // FJORDTALK_CHANNELFILESMODEL_H
