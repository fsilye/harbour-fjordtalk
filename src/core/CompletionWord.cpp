// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "CompletionWord.h"

#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextLayout>

CompletionWord::CompletionWord(QObject *parent)
    : QObject(parent)
{
}

// Not in an e-mail address, "~~struck out~~" or "10:30". A name or emoji
// in a command's arguments comes first.
CompletionWord::Word CompletionWord::find(const QString &text, bool firstLine)
{
    const Word word = findWord(text);
    const bool command = firstLine && word.trigger.isEmpty() && text.startsWith(QLatin1Char('/'))
                         && !text.startsWith(QLatin1String("//"));
    return command ? Word{text.left(1), text.mid(1)} : word;
}

CompletionWord::Word CompletionWord::findWord(const QString &text)
{
    static const QRegularExpression name(QStringLiteral("(?<![\\w@~])([@~])([^\\s@~]*)$"),
                                         QRegularExpression::UseUnicodePropertiesOption);
    static const QRegularExpression emoji(QStringLiteral("(?<!\\S)(:)([^\\s:]*)$"));
    QRegularExpressionMatch match = name.match(text);
    if (!match.hasMatch()) {
        match = emoji.match(text);
        if (match.capturedLength(2) < MinEmojiLength)
            return Word();
    }
    return {match.captured(1), match.captured(2)};
}

QQuickTextDocument *CompletionWord::document() const
{
    return m_document;
}

void CompletionWord::setDocument(QQuickTextDocument *document)
{
    if (m_document == document)
        return;
    m_document = document;
    emit documentChanged();
    refresh();
}

void CompletionWord::setCursorPosition(int position)
{
    m_cursorPosition = position;
    refresh();
}

void CompletionWord::setEnabled(bool enabled)
{
    m_enabled = enabled;
    refresh();
}

QString CompletionWord::trigger() const
{
    return m_word.trigger;
}

QString CompletionWord::term() const
{
    return m_word.term;
}

void CompletionWord::refresh()
{
    const Word word = m_enabled ? find(textBeforeCursor(), onFirstLine()) : Word();
    if (word.trigger == m_word.trigger && word.term == m_word.term)
        return;
    m_word = word;
    emit changed();
}

int CompletionWord::replace(const QString &text)
{
    refresh();
    if (m_word.trigger.isEmpty())
        return -1;
    const int start = m_cursorPosition - m_word.trigger.size() - m_word.term.size();
    const int end = m_cursorPosition + lengthAfterCursor();
    QTextDocument *document = m_document->textDocument();
    const bool spaceFollows = document->characterAt(end) == QLatin1Char(' ');
    QTextCursor cursor(document);
    cursor.setPosition(start);
    cursor.setPosition(end, QTextCursor::KeepAnchor);
    cursor.insertText(spaceFollows ? text : text + QLatin1Char(' '));
    return start + text.size() + 1;
}

// On the cursor's line, with the text the keyboard holds back.
QString CompletionWord::textBeforeCursor() const
{
    if (!m_document)
        return QString();
    const QTextBlock block = m_document->textDocument()->findBlock(m_cursorPosition);
    if (!block.isValid())
        return QString();
    return block.text().left(m_cursorPosition - block.position())
           + block.layout()->preeditAreaText();
}

bool CompletionWord::onFirstLine() const
{
    return m_document && m_document->textDocument()->findBlock(m_cursorPosition).position() == 0;
}

// Of the word the cursor is in.
int CompletionWord::lengthAfterCursor() const
{
    static const QRegularExpression rest(QStringLiteral("^\\w*(?:[.-]\\w+)*"),
                                         QRegularExpression::UseUnicodePropertiesOption);
    const QTextBlock block = m_document->textDocument()->findBlock(m_cursorPosition);
    const QString after = block.text().mid(m_cursorPosition - block.position());
    const int length = rest.match(after).capturedLength();
    const bool closed = m_word.trigger == QLatin1String(":") && after.mid(length, 1) == m_word.trigger;
    return closed ? length + 1 : length;
}
