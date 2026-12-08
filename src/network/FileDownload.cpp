// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "FileDownload.h"
#include "core/ApiError.h"
#include "core/DownloadName.h"

#include <QDir>
#include <QJsonDocument>
#include <QNetworkReply>

namespace {

const int StalledMs = 60000; // without a single byte
const int HttpOk = 200;

} // namespace

FileDownload::FileDownload(QNetworkReply *reply, const QString &folder, const QString &name,
                           qint64 size, QObject *parent)
    : QObject(parent)
    , m_reply(reply)
    , m_folder(folder)
    , m_name(DownloadName::safe(name))
    , m_size(size)
    , m_file(folder + QStringLiteral("/.fjordtalk-XXXXXX.part"))
{
    m_reply->setParent(this);
    m_stalled.setSingleShot(true);
    m_stalled.setInterval(StalledMs);
    connect(&m_stalled, &QTimer::timeout, this,
            [this]() { fail(tr("The server does not answer.")); });
    connect(m_reply, &QNetworkReply::readyRead, this, &FileDownload::takeBytes);
    connect(m_reply, &QNetworkReply::finished, this, &FileDownload::onFinished);
}

FileDownload::~FileDownload()
{
    m_reply->disconnect(this);
    m_reply->abort();
}

void FileDownload::start()
{
    m_stalled.start();
    QDir().mkpath(m_folder);
    if (!m_file.open())
        QTimer::singleShot(0, this, [this]() { fail(tr("Cannot write to Downloads.")); });
}

QString FileDownload::partPattern()
{
    return QStringLiteral(".fjordtalk-*.part");
}

// Anything else, a redirect too, is not the file.
bool FileDownload::accepted() const
{
    return m_reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == HttpOk;
}

void FileDownload::takeBytes()
{
    if (m_done || !accepted() || !m_file.isOpen())
        return;
    m_stalled.start();
    const QByteArray bytes = m_reply->readAll();
    if (m_file.write(bytes) != bytes.size()) {
        fail(tr("Cannot write to Downloads. Is the phone full?"));
        return;
    }
    m_received += bytes.size();
    emit received(m_received);
}

void FileDownload::onFinished()
{
    takeBytes();
    if (m_done || !m_file.isOpen())
        return;
    if (m_reply->error() != QNetworkReply::NoError || !accepted())
        fail(replyProblem());
    else if (m_size > 0 && m_received != m_size)
        fail(tr("The file did not arrive in full."));
    else
        save();
}

void FileDownload::save()
{
    const QString path = DownloadName::freePath(m_folder, m_name);
    if (!m_file.flush() || !m_file.rename(path)) {
        fail(tr("Cannot write to Downloads. Is the phone full?"));
        return;
    }
    m_file.setAutoRemove(false);
    // Like any other download; a temporary file is for its owner only.
    QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup
                                    | QFile::ReadOther);
    m_done = true;
    m_stalled.stop();
    emit saved(path);
}

void FileDownload::fail(const QString &message)
{
    if (m_done)
        return;
    m_done = true;
    m_stalled.stop();
    m_file.remove();
    emit failed(message);
}

QString FileDownload::replyProblem()
{
    const int status = m_reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (m_reply->error() == QNetworkReply::NoError)
        return tr("Unexpected answer from the server (%1).").arg(status);
    const QJsonDocument body = accepted() ? QJsonDocument()
                                          : QJsonDocument::fromJson(m_reply->readAll());
    return ApiError::fromReply(status, body, m_reply->errorString()).message;
}
