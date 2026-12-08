// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_MARKDOWNDOCUMENT_H
#define FJORDTALK_MARKDOWNDOCUMENT_H

#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVector>

// One part of a Markdown document, as DocumentBlock.qml shows it.
struct MarkdownBlock
{
    QString type; // "heading", "paragraph", "item", "quote", "code", "table" or "rule"
    int level = 0;   // heading: 1-6; item, paragraph: how far indented; quote: how deep
    QString text;    // StyledText; code: as written
    QString marker;  // item: a bullet, a number or a check box
    QVector<QStringList> rows; // table: StyledText; the first row is the header

    QVariantMap toMap() const;
};

// Splits a Markdown file into parts. Unlike in a chat message, lines of a
// paragraph run together, and there are tables, numbered and nested lists.
// Pictures are shown as their text: nothing is loaded from the network.
class MarkdownDocument
{
public:
    static QVector<MarkdownBlock> parse(const QString &markdown);
    static QVariantList toQml(const QString &markdown);

private:
    explicit MarkdownDocument(const QStringList &lines);

    void parseLine();
    bool takeBlank();
    bool takeFence();
    bool takeIndentedCode();
    bool takeUnderline();
    bool takeHeading();
    bool takeRule();
    bool takeTable();
    bool takeItem();
    bool takeQuote();
    void takeText();
    void finishText();
    void add(const QString &type, int level, const QString &text,
             const QString &marker = QString());
    int levelFor(int indent);
    bool isOpenParagraph() const;
    QString line() const;

    QStringList m_lines;
    int m_pos = 0;
    QStringList m_text;       // the lines of m_open so far
    MarkdownBlock m_open;     // the paragraph, item or quote being read
    QVector<int> m_indents;   // of the lists around the current line
    QVector<MarkdownBlock> m_blocks;
};

#endif // FJORDTALK_MARKDOWNDOCUMENT_H
