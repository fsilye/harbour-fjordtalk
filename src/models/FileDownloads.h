// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// Saving and opening the files of messages. What can be saved (every type)
// follows Mattermost Mobile's app/screens/gallery/footer/download_with_action
// and app/actions/remote/file.ts, Copyright (c) 2015-present Mattermost, Inc.,
// Apache-2.0.

#ifndef FJORDTALK_FILEDOWNLOADS_H
#define FJORDTALK_FILEDOWNLOADS_H

#include <QHash>
#include <QObject>
#include <QVariantMap>

class ApiClient;
class FileDownload;

// Downloads the files attached to messages to ~/Downloads and opens them.
// A download goes on when the chat is closed. What was saved is remembered
// until the app is closed. QML: "fileDownloads".
class FileDownloads : public QObject
{
    Q_OBJECT
    // By file id: { busy (bool), received (bytes), path (when saved) }.
    Q_PROPERTY(QVariantMap states READ states NOTIFY statesChanged)

public:
    explicit FileDownloads(ApiClient *api, QObject *parent = nullptr);

    QVariantMap states() const;

    // size: in bytes; 0 when unknown.
    Q_INVOKABLE void save(const QString &fileId, const QString &name, double size);
    Q_INVOKABLE void cancel(const QString &fileId);
    // Whether it was saved and is still there (else it can be saved again).
    Q_INVOKABLE bool isSaved(const QString &fileId);
    // A package that Sailfish OS would install: warn before open().
    Q_INVOKABLE bool isPackage(const QString &fileId) const;
    // Opens it in the app for its type; failed() when there is none.
    Q_INVOKABLE void open(const QString &fileId);

signals:
    void statesChanged();
    void saved(const QString &name);
    void failed(const QString &message);

private:
    void setState(const QString &fileId, bool busy, qint64 received, const QString &path);
    void forget(const QString &fileId);
    void finish(const QString &fileId);
    void onReceived(const QString &fileId, qint64 bytes, qint64 size);
    QString pathOf(const QString &fileId) const;

    ApiClient *m_api;
    QString m_folder;
    QVariantMap m_states;
    QHash<QString, FileDownload *> m_running;
};

#endif // FJORDTALK_FILEDOWNLOADS_H
