// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_DOCUMENTVIEW_H
#define FJORDTALK_DOCUMENTVIEW_H

#include <QObject>
#include <QUrl>
#include <QVariantList>

class ApiClient;
class FileDownload;

// The PDF or Markdown file of a message that is being read in the app (PdfPage,
// MarkdownPage). It is fetched to the cache folder and removed from there
// when the page closes; nothing goes to Downloads. QML: "documentView".
class DocumentView : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(double received READ received NOTIFY changed) // bytes
    Q_PROPERTY(QString errorText READ errorText NOTIFY changed)
    Q_PROPERTY(QVariantList blocks READ blocks NOTIFY changed) // Markdown: see MarkdownBlock
    Q_PROPERTY(QUrl pageUrl READ pageUrl NOTIFY changed) // PDF: for a WebView

public:
    // viewerFolder: see PdfPageWriter.
    DocumentView(ApiClient *api, const QString &viewerFolder, QObject *parent = nullptr);
    ~DocumentView() override;

    bool busy() const;
    double received() const;
    QString errorText() const;
    QVariantList blocks() const;
    QUrl pageUrl() const;

    // viewer: as PostFile::viewer(). Returns a ticket for close(), so that a
    // page that closes late does not close the next page's document.
    Q_INVOKABLE int open(const QString &fileId, const QString &name, double size,
                         const QString &viewer);
    Q_INVOKABLE void close(int ticket);

signals:
    void changed();

private:
    void clear();
    void fetch(const QString &fileId, const QString &name, qint64 size, const QString &viewer);
    void onReceived(qint64 bytes, qint64 limit);
    void show(const QString &path, const QString &viewer);
    void showPdf(const QString &path);
    void showMarkdown(const QString &path);
    void fail(const QString &message);
    void stopDownload();

    ApiClient *m_api;
    QString m_viewerFolder;
    QString m_folder;
    FileDownload *m_download = nullptr;
    int m_ticket = 0;
    qint64 m_received = 0;
    QString m_errorText;
    QVariantList m_blocks;
    QUrl m_pageUrl;
};

#endif // FJORDTALK_DOCUMENTVIEW_H
