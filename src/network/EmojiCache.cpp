// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "EmojiCache.h"
#include "core/EmojiData.h"

#include <QDir>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

namespace {

const int DownloadTimeoutMs = 30000;
const int HttpOk = 200;

} // namespace

EmojiCache::EmojiCache(QObject *parent)
    : QObject(parent)
{
}

QString EmojiCache::folder()
{
    const QString path =
        QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/emoji");
    QDir().mkpath(path);
    return path;
}

void EmojiCache::start(const QString &server)
{
    ++m_generation;
    m_server = server;
    m_running = 0;
    m_queue = server.isEmpty() ? QStringList() : missingImages();
    if (m_queue.isEmpty()) {
        emit finished();
        return;
    }
    for (int i = 0; i < ParallelDownloads; ++i)
        downloadNext();
}

QStringList EmojiCache::missingImages() const
{
    const EmojiData &data = EmojiData::instance();
    QStringList missing;
    for (const EmojiData::Emoji &emoji : data.emojis()) {
        if (!data.isCached(emoji.image))
            missing.append(emoji.image);
    }
    return missing;
}

void EmojiCache::downloadNext()
{
    if (m_queue.isEmpty()) {
        if (m_running == 0)
            emit finished();
        return;
    }
    const QString image = m_queue.takeFirst();
    const QUrl url(m_server + QStringLiteral("/static/emoji/") + image + QStringLiteral(".png"));
    QNetworkReply *reply = m_network.get(QNetworkRequest(url));
    QTimer::singleShot(DownloadTimeoutMs, reply, &QNetworkReply::abort);
    const int generation = m_generation;
    ++m_running;
    connect(reply, &QNetworkReply::finished, this, [this, reply, image, generation]() {
        onDownloaded(reply, image, generation);
    });
}

void EmojiCache::onDownloaded(QNetworkReply *reply, const QString &image, int generation)
{
    reply->deleteLater();
    if (generation != m_generation)
        return;
    --m_running;
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray png = reply->readAll();
    if (reply->error() == QNetworkReply::NoError && status == HttpOk && !png.isEmpty()) {
        QSaveFile file(folder() + QLatin1Char('/') + image + QStringLiteral(".png"));
        if (file.open(QIODevice::WriteOnly) && file.write(png) == png.size() && file.commit())
            EmojiData::instance().markCached(image);
    }
    downloadNext();
}
