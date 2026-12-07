// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_NEXTCLOUDFILESMODEL_H
#define FJORDTALK_NEXTCLOUDFILESMODEL_H

#include <QAbstractListModel>
#include <QDateTime>
#include <QVector>

class NextcloudAccount;
class NextcloudClient;
struct DavResource;
struct NextcloudReply;

// The contents of one folder of the user's files in Nextcloud (WebDAV),
// folders first, for choosing a file to share in a chat. The list stays
// until the next folder has been read, so a failure leaves the user where
// they were. Hidden files are left out. QML: "nextcloudFiles".
class NextcloudFilesModel : public QAbstractListModel
{
    Q_OBJECT
    // The folder shown, e.g. "/Projects/2026"; "/" is the top.
    Q_PROPERTY(QString path READ path NOTIFY pathChanged)
    // The folder itself may be shared (never the top).
    Q_PROPERTY(bool shareable READ shareable NOTIFY pathChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        PathRole,
        FolderRole,
        KindRole, // as PostFile::kind(), or "folder"
        SizeRole,
        ModifiedAtRole,
        ShareableRole,
    };

    NextcloudFilesModel(NextcloudClient *client, NextcloudAccount *account,
                        QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString path() const;
    bool shareable() const;
    bool busy() const;
    QString errorText() const;

    Q_INVOKABLE void open(const QString &path);
    Q_INVOKABLE void openParent();
    Q_INVOKABLE void reload();
    // Back to an empty list at the top (another login, or none).
    void clear();

signals:
    void pathChanged();
    void busyChanged();
    void errorTextChanged();
    void countChanged();

private:
    struct Entry
    {
        QString name;
        QString kind;
        double size = 0;
        QDateTime modifiedAt;
        bool folder = false;
        bool shareable = false;
    };

    static Entry entryFrom(const DavResource &resource);
    QString childPath(const QString &name) const;
    void onFolder(const NextcloudReply &reply, const QString &path);
    void show(const QString &path, bool shareable, const QVector<Entry> &entries);
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    NextcloudClient *m_client;
    NextcloudAccount *m_account;
    QVector<Entry> m_entries;
    QString m_path;
    QString m_errorText;
    int m_request = 0; // replies for an earlier folder are ignored
    bool m_shareable = false;
    bool m_busy = false;
};

#endif // FJORDTALK_NEXTCLOUDFILESMODEL_H
