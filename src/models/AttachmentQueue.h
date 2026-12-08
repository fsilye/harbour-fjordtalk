// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_ATTACHMENTQUEUE_H
#define FJORDTALK_ATTACHMENTQUEUE_H

#include <QAbstractListModel>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
#include <QVector>

class ApiClient;
struct ApiResponse;

// The files waiting to go with the next message of a chat: picked in the
// media picker or taken with the camera. Each is uploaded to the channel
// at once, one after the other (POST /api/v4/files), but only attached to
// a post when the user presses Send: fileIds() goes with
// postsModel.send(text, fileIds). Removing one just leaves it unused on the
// server. files() and restore() keep them with a draft. At most MaxFiles, as
// Mattermost allows per post, and none larger than the server takes
// (MaxFileSize in its client config).
// QML: "attachments".
class AttachmentQueue : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(bool uploading READ uploading NOTIFY stateChanged)
    // Every file is uploaded (failed ones excepted) and at least one is.
    Q_PROPERTY(bool ready READ ready NOTIFY stateChanged)

public:
    enum Roles {
        KeyRole = Qt::UserRole + 1,
        NameRole,
        UrlRole,
        ImageRole,
        VideoRole,
        UploadedRole,
        FailedRole,
    };

    static constexpr int MaxFiles = 10;

    explicit AttachmentQueue(ApiClient *api, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool uploading() const;
    bool ready() const;

    // Starts over for a chat (forgets the files of the previous one).
    Q_INVOKABLE void reset(const QString &channelId);
    // Local paths or file:// URLs.
    Q_INVOKABLE void add(const QStringList &files);
    Q_INVOKABLE void remove(int key);
    Q_INVOKABLE QStringList fileIds() const;
    // The uploaded files as [{ id, name, mimeType }].
    Q_INVOKABLE QVariantList files() const;
    // Replaces the files with already uploaded ones, given like files().
    Q_INVOKABLE void restore(const QVariantList &files);

public slots:
    void clear();

signals:
    void countChanged();
    void stateChanged();
    void failed(const QString &message);

private:
    struct Item
    {
        int key;
        QString path; // empty when restored
        QString name;
        QString mimeType;
        QString fileId; // set once uploaded
        bool failed = false;
    };

    void fetchLimit();
    QStringList withoutTooLarge(const QStringList &files, QStringList *problems) const;
    void append(const QStringList &paths);
    void uploadNext();
    void onUploaded(const ApiResponse &response, int key, int generation);
    QUrl imageUrl(const Item &item) const;
    int rowOf(int key) const;

    ApiClient *m_api;
    QVector<Item> m_items;
    QString m_channelId;
    QUrl m_limitServer;      // the server m_maxFileSize is from
    qint64 m_maxFileSize = 0; // 0: not known, the server tells
    int m_nextKey = 1;
    int m_uploadingKey = 0; // 0: none
    int m_generation = 0;   // replies from before reset()/clear() are ignored
};

#endif // FJORDTALK_ATTACHMENTQUEUE_H
