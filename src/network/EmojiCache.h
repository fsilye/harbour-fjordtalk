// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_EMOJICACHE_H
#define FJORDTALK_EMOJICACHE_H

#include <QNetworkAccessManager>
#include <QObject>
#include <QStringList>

class QNetworkReply;

// Keeps a copy of every emoji picture of Mattermost's set on the phone, in
// the app's cache folder (emoji/<image>.png), so emoji show offline too.
// start() downloads, in the background and a few at a time, the pictures
// that are not there yet from the server's /static/emoji/; each one saved
// is marked in EmojiData, which then hands out the local file instead of
// the server's address. Pictures already on the phone are never fetched
// again (an emoji's picture does not change).
class EmojiCache : public QObject
{
    Q_OBJECT

public:
    static constexpr int ParallelDownloads = 4;

    explicit EmojiCache(QObject *parent = nullptr);

    static QString folder();

    // Fetches the missing pictures from this server ("https://host").
    void start(const QString &server);

signals:
    // All missing pictures were tried (some may have failed: retried next start).
    void finished();

private:
    QStringList missingImages() const;
    void downloadNext();
    void onDownloaded(QNetworkReply *reply, const QString &image, int generation);

    QNetworkAccessManager m_network;
    QStringList m_queue;
    QString m_server;
    int m_running = 0;
    int m_generation = 0; // downloads for an earlier start() are dropped
};

#endif // FJORDTALK_EMOJICACHE_H
