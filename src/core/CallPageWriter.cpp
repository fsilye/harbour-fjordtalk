// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "CallPageWriter.h"

#include <QFile>
#include <QRegularExpression>

CallPageWriter::CallPageWriter(const QString &folder)
    : m_folder(folder)
{
}

bool CallPageWriter::write(const QString &pagePath) const
{
    static const QRegularExpression scriptLine(
        QStringLiteral("^\\s*<script src=\"([A-Za-z0-9._-]+)\"></script>\\s*$"));
    QFile html(m_folder + QStringLiteral("/call.html"));
    QFile page(pagePath);
    if (!html.open(QIODevice::ReadOnly) || !page.open(QIODevice::WriteOnly))
        return false;
    bool ok = true;
    while (ok && !html.atEnd()) {
        const QByteArray line = html.readLine();
        const QRegularExpressionMatch match = scriptLine.match(QString::fromUtf8(line));
        if (!match.hasMatch()) {
            ok = page.write(line) == line.size();
            continue;
        }
        QFile script(m_folder + QLatin1Char('/') + match.captured(1));
        if (!script.open(QIODevice::ReadOnly))
            return false;
        const QByteArray content = "<script>\n" + script.readAll() + "\n</script>\n";
        ok = page.write(content) == content.size();
    }
    return ok && page.flush();
}
