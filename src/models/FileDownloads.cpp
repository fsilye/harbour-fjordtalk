// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "FileDownloads.h"
#include "network/ApiClient.h"
#include "network/FileDownload.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QStandardPaths>
#include <QUrl>

namespace {

const int ProgressSteps = 100;
const qint64 UnknownSizeStep = 256 * 1024;

void removeLeftovers(const QString &folder)
{
    QDir dir(folder);
    for (const QString &name : dir.entryList({FileDownload::partPattern()},
                                             QDir::Files | QDir::Hidden | QDir::NoSymLinks))
        dir.remove(name);
}

// Opening one starts the program it names, whoever sent it.
bool isLauncher(const QString &path)
{
    return path.endsWith(QLatin1String(".desktop"), Qt::CaseInsensitive)
        || QMimeDatabase().mimeTypeForFile(path).inherits(QStringLiteral("application/x-desktop"));
}

} // namespace

FileDownloads::FileDownloads(ApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_folder(QStandardPaths::writableLocation(QStandardPaths::DownloadLocation))
{
    removeLeftovers(m_folder);
}

QVariantMap FileDownloads::states() const
{
    return m_states;
}

void FileDownloads::save(const QString &fileId, const QString &name, double size)
{
    if (fileId.isEmpty() || m_running.contains(fileId))
        return;
    const qint64 bytes = static_cast<qint64>(size);
    auto *download = new FileDownload(m_api->download(fileId), m_folder, name, bytes, this);
    m_running.insert(fileId, download);
    connect(download, &FileDownload::received, this,
            [this, fileId, bytes](qint64 received) { onReceived(fileId, received, bytes); });
    connect(download, &FileDownload::saved, this, [this, fileId](const QString &path) {
        finish(fileId);
        setState(fileId, false, 0, path);
        emit saved(QFileInfo(path).fileName());
    });
    connect(download, &FileDownload::failed, this, [this, fileId, name](const QString &message) {
        finish(fileId);
        forget(fileId);
        emit failed(tr("Could not save %1: %2").arg(name, message));
    });
    setState(fileId, true, 0, QString());
    download->start();
}

void FileDownloads::cancel(const QString &fileId)
{
    if (!m_running.contains(fileId))
        return;
    finish(fileId);
    forget(fileId);
}

bool FileDownloads::isSaved(const QString &fileId)
{
    const QString path = pathOf(fileId);
    if (path.isEmpty())
        return false;
    if (QFileInfo::exists(path))
        return true;
    forget(fileId);
    return false;
}

bool FileDownloads::isPackage(const QString &fileId) const
{
    const QString path = pathOf(fileId);
    for (const QString &suffix : {QStringLiteral(".rpm"), QStringLiteral(".apk")}) {
        if (path.endsWith(suffix, Qt::CaseInsensitive))
            return true;
    }
    return QMimeDatabase().mimeTypeForFile(path).inherits(QStringLiteral("application/x-rpm"));
}

void FileDownloads::open(const QString &fileId)
{
    const QString path = pathOf(fileId);
    if (path.isEmpty())
        return;
    if (isLauncher(path) || !QDesktopServices::openUrl(QUrl::fromLocalFile(path)))
        emit failed(tr("%1 cannot be opened from here. It is in Downloads.")
                        .arg(QFileInfo(path).fileName()));
}

void FileDownloads::setState(const QString &fileId, bool busy, qint64 received,
                             const QString &path)
{
    m_states.insert(fileId, QVariantMap{{QStringLiteral("busy"), busy},
                                        {QStringLiteral("received"), static_cast<double>(received)},
                                        {QStringLiteral("path"), path}});
    emit statesChanged();
}

void FileDownloads::forget(const QString &fileId)
{
    if (m_states.remove(fileId) > 0)
        emit statesChanged();
}

// Called from the download's own signals too, hence deleted later; that also
// stops it and removes its unfinished file.
void FileDownloads::finish(const QString &fileId)
{
    FileDownload *download = m_running.take(fileId);
    download->disconnect(this);
    download->deleteLater();
}

// The chat shows whole percents; every message looks again at each change.
void FileDownloads::onReceived(const QString &fileId, qint64 bytes, qint64 size)
{
    const qint64 shown = static_cast<qint64>(
        m_states.value(fileId).toMap().value(QStringLiteral("received")).toDouble());
    const qint64 step = size > 0 ? qMax<qint64>(1, size / ProgressSteps) : UnknownSizeStep;
    if (bytes / step != shown / step)
        setState(fileId, true, bytes, QString());
}

QString FileDownloads::pathOf(const QString &fileId) const
{
    return m_states.value(fileId).toMap().value(QStringLiteral("path")).toString();
}
