// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// What starts a suggestion follows Mattermost Mobile (app/constants/
// autocomplete.ts and app/components/autocomplete, Copyright (c) 2015-present
// Mattermost, Inc., Apache-2.0), except that a name ends at a space.

#ifndef FJORDTALK_COMPLETIONWORD_H
#define FJORDTALK_COMPLETIONWORD_H

#include <QObject>
#include <QPointer>
#include <QQuickTextDocument>
#include <QString>

// The word being written in a QML TextEdit, when it is one that suggestions
// can complete: "@name", "~channel" or ":emoji", or else a slash command
// with what follows it ("/invite @kari"), when the message starts with it. It includes what the
// keyboard holds back until the word is finished (the preedit text), which
// is not in TextEdit.text. Bind cursorPosition to the TextEdit's, and call
// refresh() in its onCursorRectangleChanged, which also comes when only the
// text held back has changed. QML type: FjordTalk 1.0 CompletionWord.
class CompletionWord : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQuickTextDocument *document READ document WRITE setDocument NOTIFY documentChanged)
    Q_PROPERTY(int cursorPosition MEMBER m_cursorPosition WRITE setCursorPosition)
    // Off: there is no word.
    Q_PROPERTY(bool enabled MEMBER m_enabled WRITE setEnabled)
    // "@", "~", ":" or "/"; empty when there is no such word at the cursor.
    Q_PROPERTY(QString trigger READ trigger NOTIFY changed)
    // What follows the trigger.
    Q_PROPERTY(QString term READ term NOTIFY changed)

public:
    struct Word
    {
        QString trigger;
        QString term;
    };

    static constexpr int MinEmojiLength = 2; // ":-" and ":p" are not searched for

    explicit CompletionWord(QObject *parent = nullptr);

    // The word that ends a text, which is the line up to the cursor;
    // firstLine: the message's first line, where a command can be.
    static Word find(const QString &text, bool firstLine = false);

    QQuickTextDocument *document() const;
    void setDocument(QQuickTextDocument *document);
    void setCursorPosition(int position);
    void setEnabled(bool enabled);
    QString trigger() const;
    QString term() const;

    Q_INVOKABLE void refresh();
    // Puts text and a space in the place of the word, also of the part after
    // the cursor, and returns where the cursor goes; -1 when there is no
    // word. The keyboard must hold nothing back (Qt.inputMethod.commit()).
    Q_INVOKABLE int replace(const QString &text);

signals:
    void documentChanged();
    void changed();

private:
    static Word findWord(const QString &text);
    QString textBeforeCursor() const;
    bool onFirstLine() const;
    int lengthAfterCursor() const;

    QPointer<QQuickTextDocument> m_document;
    int m_cursorPosition = 0;
    bool m_enabled = false;
    Word m_word;
};

#endif // FJORDTALK_COMPLETIONWORD_H
