// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    ChatInput - where a chat message is written: a text box three lines
    high (it scrolls beyond that) with a send button on its right. In rich
    mode (setRich(true)) it is a what-you-see-is-what-you-get editor, and
    a row of buttons sits right above the text box: H (heading 1, 2, 3),
    B, I, link, bulleted list, numbered list and emoji. The message is sent
    as Markdown. In simple mode the text is sent as typed.

    Properties:
        rich (bool, read-only)  - the rich text editor is on.
        composing (bool, read-only) - the keyboard holds a word back until it
                                  is finished; commit() puts it into the text.
        wordTrigger, wordTerm (string, read-only) - the "@name", "~channel" or
                                  ":emoji" being written, e.g. "@" and "na";
                                  both empty when there is none.
        busy (bool)             - a message is being sent; disables sending.
        hasAttachments (bool)   - files are ready to go along; the message
                                  may then be sent without text.
        attachmentsBusy (bool)  - files are still uploading; disables sending.
        placeholderText (string)

    Signals:
        sendRequested(string text) - text is Markdown in rich mode, except
                              for a slash command ("/away"), which is
                              always plain text.
        linkRequested()            - the link button; answer with insertLink().
        emojiRequested()           - the emoji button; answer with insertText().
        wordChanged()              - of wordTrigger and wordTerm; suggest
                                     something, and answer with complete().
        typed()                    - the user changed the text (for "is typing").
        edited()                   - the text or its formatting changed, other
                                     than by setText() and clear().

    Functions:
        setRich(on)           - switches editors, keeping the text (rich ->
                                simple turns the formatting into Markdown).
        insertLink(url, text) - at the cursor.
        insertText(text)      - at the cursor, e.g. an emoji.
        addLink(url, text)    - at the cursor, in either editor (simple:
                                as Markdown).
        complete(text)        - puts text in the place of that word.
        content()             - the text as it would be sent, without a word
                                still held back.
        commit()              - takes over the word the keyboard holds back.
        setText(text)         - replaces the text; the cursor goes to its end.
        clear()

    Example:
        ChatInput {
            width: parent.width
            onSendRequested: backend.send(text)
            onLinkRequested: pageStack.push(linkDialog)
        }
*/
import QtQuick 2.6
import Sailfish.Silica 1.0
import "." // the FontScale singleton needs an explicit import
import FjordTalk 1.0

Column {
    id: root

    // Set by setRich() only. The button row follows this flag directly, so
    // it shows even if the formatting helper cannot do its part.
    readonly property bool rich: editorState.rich
    readonly property bool composing: editor.inputMethodComposing
    // Aliases: a binding would still have the old value in onWordChanged.
    property alias wordTrigger: word.trigger
    property alias wordTerm: word.term
    property bool busy
    property bool hasAttachments
    property bool attachmentsBusy
    property string placeholderText: qsTr("Write a message")

    readonly property bool hasText: editor.length > 0
                                    && editor.getText(0, editor.length).trim().length > 0
    readonly property bool canSend: !busy && !attachmentsBusy && (hasText || composing || hasAttachments)

    signal sendRequested(string text)
    signal linkRequested()
    signal emojiRequested()
    signal wordChanged()
    signal typed()
    signal edited()

    function plainText() {
        return editor.getText(0, editor.length)
    }

    function markdown() {
        var text = helper.toMarkdown()
        return text.length > 0 || !hasText ? text : plainText()
    }

    function setRich(on) {
        if (on === editorState.rich)
            return
        var content = on ? editor.text : markdown()
        editorState.rich = on
        if (on)
            helper.setPlainText(content)
        else
            editor.text = content
    }

    function insertLink(url, text) {
        helper.insertLink(editorState.linkPosition, editorState.linkPosition, url, text)
        editor.forceActiveFocus()
    }

    // The cursor is remembered when the picker opens: the editor loses focus.
    function insertText(text) {
        var position = editorState.insertPosition
        editor.insert(position, text)
        editor.cursorPosition = position + text.length
        editor.forceActiveFocus()
    }

    // Square brackets would end the link's text in Markdown.
    function addLink(url, text) {
        var label = text.replace(/\[/g, "(").replace(/\]/g, ")")
        editorState.linkPosition = editor.cursorPosition
        editorState.insertPosition = editor.cursorPosition
        if (rich)
            insertLink(url, label)
        else
            insertText("[" + label + "](" + url + ") ")
    }

    function complete(text) {
        commit()
        var position = word.replace(text)
        if (position >= 0)
            editor.cursorPosition = position
    }

    function requestEmoji() {
        commit()
        editorState.insertPosition = editor.cursorPosition
        emojiRequested()
    }

    function requestLink() {
        commit()
        editorState.linkPosition = editor.cursorPosition
        linkRequested()
    }

    function commit() {
        if (composing)
            Qt.inputMethod.commit()
    }

    function send() {
        commit()
        if (canSend)
            sendRequested(content())
    }

    function content() {
        if (!rich)
            return editor.text
        var plain = plainText()
        return plain.charAt(0) === "/" ? plain : markdown()
    }

    function setText(text) {
        editorState.replacing = true
        if (rich)
            helper.setPlainText(text)
        else
            editor.text = text
        editor.cursorPosition = editor.length
        editorState.replacing = false
    }

    function clear() {
        editorState.replacing = true
        editor.text = ""
        editorState.replacing = false
    }

    spacing: Theme.paddingSmall

    QtObject {
        id: editorState

        property bool rich
        property int linkPosition
        property int insertPosition
        property bool replacing // by setText() or clear()
    }

    RichTextHelper {
        id: helper

        document: editorState.rich ? editor.textDocument : null
        cursorPosition: editor.cursorPosition
        selectionStart: editor.selectionStart
        selectionEnd: editor.selectionEnd
        baseFontSize: editor.font.pixelSize
        linkColor: Theme.highlightColor
    }

    CompletionWord {
        id: word

        document: editor.textDocument
        cursorPosition: editor.cursorPosition
        enabled: editor.activeFocus
        onChanged: root.wordChanged()
    }

    // The formatting buttons, one after the other right above the text box;
    // they shrink to fit a narrow screen.
    Row {
        id: toolbar

        readonly property real buttonSize: Math.min(Theme.itemSizeSmall * Math.min(FontScale.factor, 1.3),
                                                    width / 7)

        x: Theme.horizontalPageMargin - Theme.paddingSmall
        width: parent.width - 2 * x
        height: editorState.rich ? buttonSize : 0
        visible: editorState.rich

        FormatButton {
            width: toolbar.buttonSize
            text: helper.heading > 0 ? "H" + helper.heading : "H"
            bold: true
            checked: helper.heading > 0
            onClicked: helper.nextHeading()
        }

        FormatButton {
            width: toolbar.buttonSize
            text: "B"
            bold: true
            checked: helper.bold
            onClicked: helper.toggleBold()
        }

        FormatButton {
            width: toolbar.buttonSize
            text: "I"
            italic: true
            checked: helper.italic
            onClicked: helper.toggleItalic()
        }

        FormatButton {
            width: toolbar.buttonSize
            iconName: "link"
            onClicked: root.requestLink()
        }

        FormatButton {
            width: toolbar.buttonSize
            iconName: "list-bullet"
            checked: helper.bulletList
            onClicked: helper.toggleBulletList()
        }

        FormatButton {
            width: toolbar.buttonSize
            iconName: "list-number"
            checked: helper.numberedList
            onClicked: helper.toggleNumberedList()
        }

        FormatButton {
            width: toolbar.buttonSize
            iconName: "emoji"
            onClicked: root.requestEmoji()
        }
    }

    Item {
        width: parent.width
        height: box.height

        Rectangle {
            id: box

            anchors.left: parent.left
            anchors.leftMargin: Theme.horizontalPageMargin
            anchors.right: sendButton.left
            anchors.rightMargin: Theme.paddingMedium
            height: 3 * probe.height + 2 * Theme.paddingMedium
            radius: Theme.paddingMedium
            color: Theme.rgba(Theme.primaryColor, 0.08)
            border.width: editor.activeFocus ? 2 : 0
            border.color: Theme.highlightColor

            Text {
                id: probe // the height of one line

                text: "Ag"
                font: editor.font
                visible: false
            }

            Flickable {
                id: flick

                function ensureVisible(r) {
                    if (contentY >= r.y)
                        contentY = r.y
                    else if (contentY + height <= r.y + r.height)
                        contentY = r.y + r.height - height
                }

                anchors.fill: parent
                anchors.margins: Theme.paddingMedium
                contentWidth: width
                contentHeight: editor.paintedHeight
                clip: true
                flickableDirection: Flickable.VerticalFlick
                // Only when there is more to see: else a drag on the box goes
                // to the page, which opens the push-up menu.
                interactive: contentHeight > height

                TextEdit {
                    id: editor

                    width: flick.width
                    wrapMode: TextEdit.Wrap
                    textFormat: editorState.rich ? TextEdit.RichText : TextEdit.PlainText
                    font.pixelSize: Theme.fontSizeMedium
                    font.family: Theme.fontFamily
                    color: Theme.primaryColor
                    selectionColor: Theme.rgba(Theme.highlightColor, 0.4)
                    selectedTextColor: Theme.highlightColor
                    onCursorRectangleChanged: {
                        flick.ensureVisible(cursorRectangle)
                        word.refresh()
                    }
                    onTextChanged: {
                        if (editorState.replacing)
                            return
                        root.edited()
                        if (activeFocus && length > 0)
                            root.typed()
                    }
                }
            }

            Label {
                x: Theme.paddingMedium
                y: Theme.paddingMedium
                text: root.placeholderText
                font: editor.font
                color: Theme.secondaryColor
                visible: editor.length === 0 && !editor.activeFocus
            }

            MouseArea {
                anchors.fill: parent
                z: -1
                onClicked: editor.forceActiveFocus()
            }
        }

        BackgroundItem {
            id: sendButton

            anchors.right: parent.right
            anchors.rightMargin: Theme.horizontalPageMargin - Theme.paddingMedium
            anchors.verticalCenter: box.verticalCenter
            width: Theme.itemSizeSmall
            height: width
            enabled: root.canSend
            onClicked: root.send()

            LineIcon {
                anchors.centerIn: parent
                name: "send"
                size: Theme.iconSizeMedium
                color: Theme.highlightColor
                highlightColor: Theme.primaryColor
                highlighted: sendButton.highlighted
                opacity: root.canSend ? 1.0 : Theme.opacityLow
            }
        }
    }
}
