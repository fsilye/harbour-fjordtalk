// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "DocumentView.h"
#include "core/MarkdownDocument.h"
#include "core/PdfPageWriter.h"
#include "network/ApiClient.h"
#include "network/FileDownload.h"

#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTextStream>

namespace {

const QString Pdf = QStringLiteral("pdf");
// The phone's memory holds a PDF several times over while it is shown.
const qint64 MaxPdfBytes = 50 * 1024 * 1024;
const qint64 MaxMarkdownBytes = 2 * 1024 * 1024;
const qint64 ProgressStep = 64 * 1024;

qint64 limitFor(const QString &viewer)
{
    return viewer == Pdf ? MaxPdfBytes : MaxMarkdownBytes;
}

} // namespace

DocumentView::DocumentView(ApiClient *api, const QString &viewerFolder, QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_viewerFolder(viewerFolder)
    , m_folder(QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
               + QStringLiteral("/documents"))
{
    clear(); // what a crash may have left
}

DocumentView::~DocumentView()
{
    clear();
}

bool DocumentView::busy() const
{
    return m_download != nullptr;
}

double DocumentView::received() const
{
    return m_received;
}

QString DocumentView::errorText() const
{
    return m_errorText;
}

QVariantList DocumentView::blocks() const
{
    return m_blocks;
}

QUrl DocumentView::pageUrl() const
{
    return m_pageUrl;
}

int DocumentView::open(const QString &fileId, const QString &name, double size,
                       const QString &viewer)
{
    clear();
    if (size > limitFor(viewer))
        m_errorText = tr("The document is too large to be shown here. Save it to Downloads from "
                         "the message's menu instead.");
    else
        fetch(fileId, name, static_cast<qint64>(size), viewer);
    emit changed();
    return ++m_ticket;
}

void DocumentView::close(int ticket)
{
    if (ticket != m_ticket)
        return;
    clear();
    emit changed();
}

void DocumentView::clear()
{
    stopDownload();
    m_received = 0;
    m_errorText.clear();
    m_blocks.clear();
    m_pageUrl.clear();
    QDir(m_folder).removeRecursively();
}

void DocumentView::fetch(const QString &fileId, const QString &name, qint64 size,
                         const QString &viewer)
{
    const qint64 limit = limitFor(viewer);
    m_download = new FileDownload(m_api->download(fileId), m_folder, name, size, this);
    connect(m_download, &FileDownload::received, this,
            [this, limit](qint64 bytes) { onReceived(bytes, limit); });
    connect(m_download, &FileDownload::saved, this, [this, viewer](const QString &path) {
        stopDownload();
        show(path, viewer);
        emit changed();
    });
    connect(m_download, &FileDownload::failed, this, &DocumentView::fail);
    m_download->start();
}

// The size is not always known beforehand.
void DocumentView::onReceived(qint64 bytes, qint64 limit)
{
    if (bytes > limit) {
        fail(tr("The document is too large to be shown here. Save it to Downloads from the "
                "message's menu instead."));
        return;
    }
    const bool step = bytes / ProgressStep != m_received / ProgressStep;
    m_received = bytes;
    if (step)
        emit changed();
}

void DocumentView::show(const QString &path, const QString &viewer)
{
    if (viewer == Pdf)
        showPdf(path);
    else
        showMarkdown(path);
    QFile::remove(path);
}

void DocumentView::showPdf(const QString &path)
{
    const PdfPageWriter writer(m_viewerFolder, tr("The document cannot be shown."),
                               tr("The document has a password. Save it to Downloads from the "
                                  "message's menu and open it in another app."));
    // A new name each time, as the WebView may remember the last one.
    const QString page = m_folder + QStringLiteral("/view-%1.html").arg(m_ticket);
    if (writer.write(path, page))
        m_pageUrl = QUrl::fromLocalFile(page);
    else
        m_errorText = tr("The document cannot be shown. Is the phone full?");
}

void DocumentView::showMarkdown(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        m_errorText = tr("The document cannot be shown.");
        return;
    }
    QTextStream stream(&file); // finds UTF-16 by itself
    stream.setCodec("UTF-8");
    m_blocks = MarkdownDocument::toQml(stream.readAll());
    if (m_blocks.isEmpty())
        m_errorText = tr("The document is empty.");
}

void DocumentView::fail(const QString &message)
{
    stopDownload();
    m_errorText = message;
    emit changed();
}

// Also called from the download's own signals, hence deleted later.
void DocumentView::stopDownload()
{
    if (!m_download)
        return;
    m_download->disconnect(this);
    m_download->deleteLater();
    m_download = nullptr;
}
