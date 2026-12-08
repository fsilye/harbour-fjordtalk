// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Markdown.h"
#include "EmojiData.h"

#include <QRegularExpression>
#include <QStringList>

namespace {

const QString Fence = QStringLiteral("```");
// The time for emphasis grows with the square of the length: a line of this
// length takes a few milliseconds, one as long as a whole message seconds.
const int MaxEmphasisLength = 4000;
const QChar Backtick = QLatin1Char('`');

QString code(const QString &text)
{
    QString escaped = text.toHtmlEscaped();
    escaped.replace(QLatin1Char(' '), QStringLiteral("&nbsp;"));
    return QStringLiteral("<tt>") + escaped + QStringLiteral("</tt>");
}

// Bold, italic and strikethrough in already escaped text.
QString emphasis(QString text)
{
    if (text.size() > MaxEmphasisLength)
        return text;
    static const QRegularExpression bold(QStringLiteral("(\\*\\*|__)(?!\\s)(.+?)(?<!\\s)\\1"));
    static const QRegularExpression strike(QStringLiteral("~~(?!\\s)(.+?)(?<!\\s)~~"));
    static const QRegularExpression italic(
        QStringLiteral("(^|[^\\w*])([*_])(?!\\s)(.+?)(?<!\\s)\\2(?!\\w)"));
    text.replace(bold, QStringLiteral("<b>\\2</b>"));
    text.replace(strike, QStringLiteral("<s>\\1</s>"));
    text.replace(italic, QStringLiteral("\\1<i>\\3</i>"));
    return text;
}

// Emoji first: their short names may contain underscores, which emphasis
// would otherwise take for italics.
QString plain(const QString &text)
{
    return emphasis(EmojiData::instance().toStyledText(text.toHtmlEscaped()));
}

QString link(const QRegularExpressionMatch &match)
{
    const QString url = match.captured(2).isEmpty() ? match.captured(3) : match.captured(2);
    const QString label = match.captured(1).isEmpty() ? url.toHtmlEscaped()
                                                      : plain(match.captured(1));
    return QStringLiteral("<a href=\"%1\">%2</a>").arg(url.toHtmlEscaped(), label);
}

// [label](url) and bare http(s) URLs become links; the rest gets emphasis.
QString linksAndEmphasis(const QString &text)
{
    static const QRegularExpression links(QStringLiteral(
        "\\[([^\\]]+)\\]\\((https?://[^)\\s]+)\\)|(https?://[^\\s<>()]+)"));
    QString out;
    int pos = 0;
    QRegularExpressionMatchIterator it = links.globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        out += plain(text.mid(pos, match.capturedStart() - pos)) + link(match);
        pos = match.capturedEnd();
    }
    return out + plain(text.mid(pos));
}

QString blockLine(const QString &line)
{
    static const QRegularExpression heading(QStringLiteral("^#{1,6}\\s+(.*)$"));
    static const QRegularExpression quote(QStringLiteral("^>\\s?(.*)$"));
    static const QRegularExpression item(QStringLiteral("^\\s*[-*+]\\s+(.*)$"));
    QRegularExpressionMatch match = heading.match(line);
    if (match.hasMatch())
        return QStringLiteral("<b>") + Markdown::inlineText(match.captured(1)) + QStringLiteral("</b>");
    match = quote.match(line);
    if (match.hasMatch())
        return QString(QChar(0x258E)) + QStringLiteral(" <i>") + Markdown::inlineText(match.captured(1))
            + QStringLiteral("</i>");
    match = item.match(line);
    if (match.hasMatch())
        return QString(QChar(0x2022)) + QLatin1Char(' ') + Markdown::inlineText(match.captured(1));
    return Markdown::inlineText(line);
}

} // namespace

namespace Markdown {

// `code` spans are kept as written; an unmatched backtick stays visible.
QString inlineText(const QString &text)
{
    const QStringList parts = text.split(Backtick);
    QString out;
    for (int i = 0; i < parts.size(); ++i) {
        const bool odd = i % 2 == 1;
        const bool closed = parts.size() % 2 == 1 || i < parts.size() - 1;
        if (odd && closed)
            out += code(parts.at(i));
        else
            out += (odd ? QString(Backtick) : QString()) + linksAndEmphasis(parts.at(i));
    }
    return out;
}

QString toStyledText(const QString &markdown)
{
    QStringList out;
    bool inCodeBlock = false;
    for (const QString &line : markdown.split(QLatin1Char('\n'))) {
        if (line.trimmed().startsWith(Fence)) {
            inCodeBlock = !inCodeBlock;
            continue;
        }
        out.append(inCodeBlock ? code(line) : blockLine(line));
    }
    return out.join(QStringLiteral("<br>"));
}

} // namespace Markdown
