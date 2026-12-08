// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "PdfPageWriter.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

namespace {

const qint64 ChunkBytes = 3 * 256 * 1024; // base64 takes 3 bytes at a time

bool copyFile(const QString &path, QIODevice *out)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const QByteArray content = file.readAll();
    return out->write(content) == content.size();
}

bool writeDocument(const QString &path, QIODevice *out)
{
    QFile pdf(path);
    if (!pdf.open(QIODevice::ReadOnly))
        return false;
    while (!pdf.atEnd()) {
        const QByteArray bytes = pdf.read(ChunkBytes);
        if (bytes.isEmpty())
            return false;
        const QByteArray line = "chunks.push(\"" + bytes.toBase64() + "\");\n";
        if (out->write(line) != line.size())
            return false;
    }
    return true;
}

} // namespace

PdfPageWriter::PdfPageWriter(const QString &viewerFolder, const QString &failedText,
                             const QString &passwordText)
    : m_viewerFolder(viewerFolder)
    , m_failedText(failedText)
    , m_passwordText(passwordText)
{
}

bool PdfPageWriter::write(const QString &pdfPath, const QString &pagePath) const
{
    QFile viewer(m_viewerFolder + QStringLiteral("/viewer.html"));
    QFile page(pagePath);
    if (!viewer.open(QIODevice::ReadOnly) || !page.open(QIODevice::WriteOnly))
        return false;
    const QJsonObject texts{{QStringLiteral("failed"), m_failedText},
                            {QStringLiteral("password"), m_passwordText}};
    bool ok = true;
    while (ok && !viewer.atEnd()) {
        const QByteArray line = viewer.readLine();
        if (line == "@@library@@\n")
            ok = copyFile(m_viewerFolder + QStringLiteral("/pdf.min.js"), &page);
        else if (line == "@@worker@@\n")
            ok = copyFile(m_viewerFolder + QStringLiteral("/pdf.worker.min.js"), &page);
        else if (line == "@@document@@\n")
            ok = page.write("texts = " + QJsonDocument(texts).toJson() + ";\n") > 0
                && writeDocument(pdfPath, &page);
        else
            ok = page.write(line) == line.size();
    }
    return ok && page.flush();
}
