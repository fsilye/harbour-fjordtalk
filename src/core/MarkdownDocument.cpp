// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "MarkdownDocument.h"
#include "Markdown.h"

#include <QRegularExpression>

#include <algorithm>

namespace {

const int TabSize = 4;
const int CodeIndent = 4;
const int MaxLevel = 6;
const int EscapedBase = 0xE000; // private use: never in a real text
const QString Paragraph = QStringLiteral("paragraph");
const QString Item = QStringLiteral("item");
const QString Quote = QStringLiteral("quote");
const QString Code = QStringLiteral("code");

using Match = QRegularExpressionMatch;

// Replaces what matches by the function's result.
template<typename Function>
QString replaced(const QString &text, const QRegularExpression &what, Function function)
{
    QString out;
    int pos = 0;
    QRegularExpressionMatchIterator it = what.globalMatch(text);
    while (it.hasNext()) {
        const Match match = it.next();
        out += text.mid(pos, match.capturedStart() - pos) + function(match);
        pos = match.capturedEnd();
    }
    return out + text.mid(pos);
}

// \* and the like become characters that mean nothing in Markdown.
QString hideEscaped(const QString &text)
{
    static const QRegularExpression escaped(
        QStringLiteral("(`[^`]*`)|\\\\([!-/:-@\\[-`{-~])"));
    return replaced(text, escaped, [](const Match &match) {
        return match.captured(1).isEmpty()
            ? QString(QChar(EscapedBase + match.captured(2).at(0).unicode()))
            : match.captured(1);
    });
}

QString showEscaped(const QString &html)
{
    static const QRegularExpression hidden(QStringLiteral("[\\x{E021}-\\x{E07E}]"));
    return replaced(html, hidden, [](const Match &match) {
        return QString(QChar(match.captured().at(0).unicode() - EscapedBase)).toHtmlEscaped();
    });
}

// A picture as its text: part of a link when it is inside one, else a link to
// the picture.
QString withoutPictures(QString text)
{
    static const QRegularExpression linked(
        QStringLiteral("\\[!\\[([^\\]]*)\\]\\([^)]*\\)\\](?=\\()"));
    static const QRegularExpression unnamed(QStringLiteral("!\\[\\]\\(([^)\\s]*)[^)]*\\)"));
    static const QRegularExpression named(QStringLiteral("!(?=\\[[^\\]]+\\]\\()"));
    text.replace(linked, QStringLiteral("[\\1]"));
    text.replace(unnamed, QStringLiteral("\\1"));
    return text.remove(named);
}

// Links as Markdown::inlineText knows them: to the web, without a title.
// Those to other files lead nowhere here and become text.
QString simpleLinks(QString text)
{
    static const QRegularExpression title(
        QStringLiteral("\\]\\(<?(https?://[^)\\s>]+)>?\\s+(\"[^\"]*\"|'[^']*')\\)"));
    static const QRegularExpression local(
        QStringLiteral("\\[([^\\]]+)\\]\\((?!https?://)[^)]*\\)"));
    static const QRegularExpression bare(QStringLiteral("<(https?://[^>\\s]+)>"));
    text.replace(title, QStringLiteral("](\\1)"));
    text.replace(local, QStringLiteral("\\1"));
    return text.replace(bare, QStringLiteral("[\\1](\\1)"));
}

// Everything but the `code`.
QString simplified(const QString &text)
{
    static const QRegularExpression outside(QStringLiteral("(`[^`]*`)|([^`]+)"));
    return replaced(text, outside, [](const Match &match) {
        return match.captured(1).isEmpty() ? simpleLinks(withoutPictures(match.captured(2)))
                                           : match.captured(1);
    });
}

QString toHtml(const QString &markdown)
{
    static const QRegularExpression lineBreak(QStringLiteral("<br\\s*/?>"),
                                              QRegularExpression::CaseInsensitiveOption);
    QStringList lines;
    const QString text = QString(markdown).replace(lineBreak, QStringLiteral("\n"));
    for (const QString &line : text.split(QLatin1Char('\n')))
        lines.append(showEscaped(Markdown::inlineText(simplified(hideEscaped(line)))));
    return lines.join(QStringLiteral("<br>"));
}

// The lines of a paragraph run together, unless one ends in two spaces or a
// backslash.
QString joined(const QStringList &lines)
{
    QString text;
    for (const QString &line : lines) {
        const bool slash = line.endsWith(QLatin1Char('\\'));
        const bool hard = slash || line.endsWith(QLatin1String("  "));
        text += (slash ? line.left(line.size() - 1) : line).trimmed()
            + QLatin1Char(hard ? '\n' : ' ');
    }
    return text.trimmed();
}

int indentOf(const QString &line)
{
    int indent = 0;
    while (indent < line.size() && line.at(indent) == QLatin1Char(' '))
        ++indent;
    return indent;
}

// "| a | b |" -> a, b; a \| or a | in `code` is not a border.
QStringList cells(QString line)
{
    static const QRegularExpression cell(QStringLiteral("((?:`[^`]*`|\\\\.|[^|])*)(?:\\||$)"));
    line = line.trimmed();
    if (line.startsWith(QLatin1Char('|')))
        line.remove(0, 1);
    QStringList result;
    QRegularExpressionMatchIterator it = cell.globalMatch(line);
    while (it.hasNext()) {
        const Match match = it.next();
        if (match.capturedStart() < line.size())
            result.append(toHtml(match.captured(1).trimmed()));
    }
    return result;
}

// In the middle of a paragraph, "1986. It was..." is no list.
bool startsList(const QString &marker)
{
    return marker.size() == 1 || marker == QLatin1String("1.") || marker == QLatin1String("1)");
}

bool isTableBorder(const QString &line)
{
    static const QRegularExpression border(
        QStringLiteral("^\\s*\\|?\\s*:?-+:?\\s*(\\|\\s*:?-+:?\\s*)*\\|?\\s*$"));
    return line.contains(QLatin1Char('|')) && border.match(line).hasMatch();
}

// Line ends, tabs, and comments, which are not for the reader.
QStringList linesOf(QString markdown)
{
    static const QRegularExpression comment(QStringLiteral("^<!--.*?-->[ \\t]*$"),
                                            QRegularExpression::MultilineOption
                                                | QRegularExpression::DotMatchesEverythingOption);
    markdown.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    markdown.replace(QLatin1Char('\r'), QLatin1Char('\n'));
    markdown.replace(QLatin1Char('\t'), QString(TabSize, QLatin1Char(' ')));
    return markdown.remove(comment).split(QLatin1Char('\n'));
}

} // namespace

QVariantMap MarkdownBlock::toMap() const
{
    QVariantList table;
    for (const QStringList &row : rows)
        table.append(QVariant(row));
    return {{QStringLiteral("type"), type},     {QStringLiteral("level"), level},
            {QStringLiteral("text"), text},     {QStringLiteral("marker"), marker},
            {QStringLiteral("rows"), table}};
}

QVector<MarkdownBlock> MarkdownDocument::parse(const QString &markdown)
{
    MarkdownDocument document(linesOf(markdown));
    while (document.m_pos < document.m_lines.size())
        document.parseLine();
    document.finishText();
    return document.m_blocks;
}

QVariantList MarkdownDocument::toQml(const QString &markdown)
{
    QVariantList list;
    for (const MarkdownBlock &block : parse(markdown))
        list.append(block.toMap());
    return list;
}

MarkdownDocument::MarkdownDocument(const QStringList &lines)
    : m_lines(lines)
{
}

// Each take... moves on past what it took.
void MarkdownDocument::parseLine()
{
    const bool taken = takeBlank() || takeFence() || takeIndentedCode() || takeUnderline()
        || takeHeading() || takeRule() || takeTable() || takeItem() || takeQuote();
    if (!taken)
        takeText();
}

bool MarkdownDocument::takeBlank()
{
    if (!line().trimmed().isEmpty())
        return false;
    finishText();
    ++m_pos;
    return true;
}

// ``` or ~~~ to the same again, or to the end.
bool MarkdownDocument::takeFence()
{
    static const QRegularExpression fence(QStringLiteral("^(\\s*)(`{3,}|~{3,})[^`]*$"));
    const Match match = fence.match(line());
    if (!match.hasMatch())
        return false;
    finishText();
    const int indent = match.captured(1).size();
    QStringList code;
    for (++m_pos; m_pos < m_lines.size(); ++m_pos) {
        const QString text = line().trimmed();
        if (text.startsWith(match.captured(2)) && text.count(text.at(0)) == text.size())
            break;
        code.append(line().mid(qMin(indent, indentOf(line()))));
    }
    ++m_pos;
    add(Code, 0, code.join(QLatin1Char('\n')));
    return true;
}

// Not in a list, where the indent means that it belongs to an item.
bool MarkdownDocument::takeIndentedCode()
{
    if (!m_text.isEmpty() || !m_indents.isEmpty() || indentOf(line()) < CodeIndent)
        return false;
    QStringList code;
    for (; m_pos < m_lines.size(); ++m_pos) {
        if (!line().trimmed().isEmpty() && indentOf(line()) < CodeIndent)
            break;
        code.append(line().mid(CodeIndent));
    }
    while (code.last().trimmed().isEmpty())
        code.removeLast();
    add(Code, 0, code.join(QLatin1Char('\n')));
    return true;
}

// A heading with === or --- below it.
bool MarkdownDocument::takeUnderline()
{
    static const QRegularExpression underline(QStringLiteral("^ {0,3}(=+|-+)\\s*$"));
    const Match match = underline.match(line());
    if (!match.hasMatch() || !isOpenParagraph())
        return false;
    const QString text = joined(m_text);
    m_text.clear();
    m_indents.clear();
    add(QStringLiteral("heading"), match.captured(1).startsWith(QLatin1Char('=')) ? 1 : 2,
        toHtml(text));
    ++m_pos;
    return true;
}

bool MarkdownDocument::takeHeading()
{
    static const QRegularExpression heading(
        QStringLiteral("^ {0,3}(#{1,6})(?:\\s+(.*?))?(?:\\s+#+)?\\s*$"));
    const Match match = heading.match(line());
    if (!match.hasMatch())
        return false;
    finishText();
    m_indents.clear();
    add(QStringLiteral("heading"), match.captured(1).size(), toHtml(match.captured(2)));
    ++m_pos;
    return true;
}

bool MarkdownDocument::takeRule()
{
    static const QRegularExpression rule(QStringLiteral("^ {0,3}([-*_])(\\s*\\1){2,}\\s*$"));
    if (!rule.match(line()).hasMatch())
        return false;
    finishText();
    m_indents.clear();
    add(QStringLiteral("rule"), 0, QString());
    ++m_pos;
    return true;
}

bool MarkdownDocument::takeTable()
{
    if (!line().contains(QLatin1Char('|')) || m_pos + 1 >= m_lines.size()
        || !isTableBorder(m_lines.at(m_pos + 1)))
        return false;
    finishText();
    if (indentOf(line()) == 0)
        m_indents.clear();
    MarkdownBlock table;
    table.type = QStringLiteral("table");
    table.rows.append(cells(line()));
    const int columns = table.rows.first().size();
    for (m_pos += 2; m_pos < m_lines.size() && line().contains(QLatin1Char('|')); ++m_pos) {
        QStringList row = cells(line()).mid(0, columns);
        while (row.size() < columns)
            row.append(QString());
        table.rows.append(row);
    }
    m_blocks.append(table);
    return true;
}

bool MarkdownDocument::takeItem()
{
    static const QRegularExpression item(
        QStringLiteral("^(\\s*)([-*+]|\\d{1,9}[.)])(?:\\s+(.*))?$"));
    static const QRegularExpression task(QStringLiteral("^\\[([ xX])\\]\\s+"));
    const Match match = item.match(line());
    if (!match.hasMatch() || (isOpenParagraph() && !startsList(match.captured(2))))
        return false;
    finishText();
    QString text = match.captured(3);
    QString marker = match.captured(2).size() > 1 ? match.captured(2) : QString(QChar(0x2022));
    const Match box = task.match(text);
    if (box.hasMatch()) {
        marker = QChar(box.captured(1) == QLatin1String(" ") ? 0x2610 : 0x2611);
        text.remove(0, box.capturedLength());
    }
    m_open.type = Item;
    m_open.level = levelFor(match.captured(1).size());
    m_open.marker = marker;
    m_text.append(text);
    ++m_pos;
    return true;
}

bool MarkdownDocument::takeQuote()
{
    static const QRegularExpression quote(QStringLiteral("^\\s*((?:>\\s?)+)(.*)$"));
    const Match match = quote.match(line());
    if (!match.hasMatch())
        return false;
    if (indentOf(line()) == 0)
        m_indents.clear();
    const int depth = qMin(MaxLevel, match.captured(1).count(QLatin1Char('>')));
    const bool empty = match.captured(2).trimmed().isEmpty();
    if (empty || m_open.type != Quote || m_open.level != depth)
        finishText();
    m_open.type = Quote;
    m_open.level = depth;
    if (!empty)
        m_text.append(match.captured(2));
    ++m_pos;
    return true;
}

// Goes on with the open paragraph, item or quote, or starts a paragraph:
// part of a list item when it is indented like one.
void MarkdownDocument::takeText()
{
    if (m_text.isEmpty()) {
        const int indent = indentOf(line());
        while (!m_indents.isEmpty() && indent <= m_indents.last())
            m_indents.removeLast();
        m_open = MarkdownBlock();
        m_open.type = Paragraph;
        m_open.level = qMin(MaxLevel, m_indents.size());
    }
    m_text.append(line());
    ++m_pos;
}

void MarkdownDocument::finishText()
{
    if (!m_text.isEmpty())
        add(m_open.type, m_open.level, toHtml(joined(m_text)), m_open.marker);
    m_text.clear();
    m_open = MarkdownBlock();
}

void MarkdownDocument::add(const QString &type, int level, const QString &text,
                           const QString &marker)
{
    MarkdownBlock block;
    block.type = type;
    block.level = level;
    block.text = text;
    block.marker = marker;
    m_blocks.append(block);
}

// An item further in than the one before starts a list inside it.
int MarkdownDocument::levelFor(int indent)
{
    while (!m_indents.isEmpty() && indent < m_indents.last())
        m_indents.removeLast();
    if (m_indents.isEmpty() || indent > m_indents.last() + 1)
        m_indents.append(indent);
    return qMin(MaxLevel, m_indents.size() - 1);
}

bool MarkdownDocument::isOpenParagraph() const
{
    return !m_text.isEmpty() && m_open.type == Paragraph;
}

QString MarkdownDocument::line() const
{
    return m_lines.at(m_pos);
}
