// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_FILEDOWNLOAD_H
#define FJORDTALK_FILEDOWNLOAD_H

#include <QObject>
#include <QTemporaryFile>
#include <QTimer>

class QNetworkReply;

// Saves one server reply as a file. It is written piece by piece to a hidden
// file in the same folder, which gets its real name once everything is there;
// nothing is left behind after a failure, and no existing file is replaced.
// Emits saved() or failed() once, unless deleted before that, which cancels.
class FileDownload : public QObject
{
    Q_OBJECT

public:
    // Takes over the reply. size: how many bytes to expect; 0 when unknown.
    FileDownload(QNetworkReply *reply, const QString &folder, const QString &name, qint64 size,
                 QObject *parent = nullptr);
    ~FileDownload() override;

    // Opens the file; a failure is reported later, like the others.
    void start();

    // The names of the hidden files, to clean up after a crash.
    static QString partPattern();

signals:
    void received(qint64 bytes);
    void saved(const QString &path);
    void failed(const QString &message);

private:
    bool accepted() const;
    void takeBytes();
    void onFinished();
    void save();
    void fail(const QString &message);
    QString replyProblem();

    QNetworkReply *m_reply;
    QString m_folder;
    QString m_name;
    qint64 m_size;
    qint64 m_received = 0;
    bool m_done = false;
    QTemporaryFile m_file;
    QTimer m_stalled;
};

#endif // FJORDTALK_FILEDOWNLOAD_H
