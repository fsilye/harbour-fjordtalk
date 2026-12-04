// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    ChatInput - where a chat message is written: a text box three lines
    high (it scrolls beyond that) with a send button on its right. In rich
    mode (setRich(true)) it is a what-you-see-is-what-you-get editor with
    buttons for H (heading 1, 2, 3), B, I, link, bulleted list and
    numbered list, in a row on top of the text inside the box; the message
    is then sent as Markdown. In simple mode the text is sent as typed.

    Properties:
        rich (bool, read-only)  - the rich text editor is on.
        busy (bool)             - a message is being sent; disables sending.
        hasAttachments (bool)   - files are ready to go along; the message
                                  may then be sent without text.
        attachmentsBusy (bool)  - files are still uploading; disables sending.
        placeholderText (string)

    Signals:
        sendRequested(string text) - text is Markdown in rich mode.
        linkRequested()            - the link button; answer with insertLink().

    Functions:
        setRich(on)          - switches editors, keeping the text (rich ->
                               simple turns the formatting into Markdown).
        insertLink(url, text) - at the cursor.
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
import FjordTalk 1.0

Column {
    id: root

    readonly property bool rich: editor.textFormat === TextEdit.RichText
    property bool busy
    property bool hasAttachments
    property bool attachmentsBusy
    property string placeholderText: qsTr("Write a message")

    readonly property bool hasText: editor.length > 0 && editor.getText(0, editor.length).trim().length > 0
    readonly property bool canSend: !busy && !attachmentsBusy && (hasText || hasAttachments)
    property int linkPosition

    signal sendRequested(string text)
    signal linkRequested()

    function setRich(on) {
        if (on === rich)
            return
        var content = on ? editor.text : helper.toMarkdown()
        editor.textFormat = on ? TextEdit.RichText : TextEdit.PlainText
        if (on)
            helper.setPlainText(content)
        else
            editor.text = content
    }

    function insertLink(url, text) {
        helper.insertLink(linkPosition, linkPosition, url, text)
        editor.forceActiveFocus()
    }

    function requestLink() {
        linkPosition = editor.cursorPosition
        linkRequested()
    }

    function send() {
        if (canSend)
            sendRequested(rich ? helper.toMarkdown() : editor.text)
    }

    function clear() {
        editor.text = ""
    }

    spacing: Theme.paddingSmall

    RichTextHelper {
        id: helper

        document: root.rich ? editor.textDocument : null
        cursorPosition: editor.cursorPosition
        selectionStart: editor.selectionStart
        selectionEnd: editor.selectionEnd
        baseFontSize: editor.font.pixelSize
        linkColor: Theme.highlightColor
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
            height: toolbar.height + divider.height + 3 * probe.height + 2 * Theme.paddingMedium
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

            // The formatting buttons, one after the other on top of the text
            // (rich mode); they scroll sideways if the box is narrow.
            Flickable {
                id: toolbar

                width: parent.width
                height: root.rich ? toolbarRow.height : 0
                contentWidth: toolbarRow.x + toolbarRow.width
                flickableDirection: Flickable.HorizontalFlick
                interactive: contentWidth > width
                clip: true
                visible: root.rich

                Row {
                    id: toolbarRow

                    x: Theme.paddingSmall

                    FormatButton {
                        text: helper.heading > 0 ? "H" + helper.heading : "H"
                        bold: true
                        checked: helper.heading > 0
                        onClicked: helper.nextHeading()
                    }

                    FormatButton {
                        text: "B"
                        bold: true
                        checked: helper.bold
                        onClicked: helper.toggleBold()
                    }

                    FormatButton {
                        text: "I"
                        italic: true
                        checked: helper.italic
                        onClicked: helper.toggleItalic()
                    }

                    FormatButton {
                        iconName: "link"
                        onClicked: root.requestLink()
                    }

                    FormatButton {
                        iconName: "list-bullet"
                        checked: helper.bulletList
                        onClicked: helper.toggleBulletList()
                    }

                    FormatButton {
                        iconName: "list-number"
                        checked: helper.numberedList
                        onClicked: helper.toggleNumberedList()
                    }
                }
            }

            Rectangle {
                id: divider

                anchors.top: toolbar.bottom
                width: parent.width
                height: root.rich ? 1 : 0
                color: Theme.rgba(Theme.primaryColor, 0.2)
            }

            Flickable {
                id: flick

                function ensureVisible(r) {
                    if (contentY >= r.y)
                        contentY = r.y
                    else if (contentY + height <= r.y + r.height)
                        contentY = r.y + r.height - height
                }

                anchors.top: divider.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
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
                    textFormat: TextEdit.PlainText
                    font.pixelSize: Theme.fontSizeMedium
                    font.family: Theme.fontFamily
                    color: Theme.primaryColor
                    selectionColor: Theme.rgba(Theme.highlightColor, 0.4)
                    selectedTextColor: Theme.highlightColor
                    onCursorRectangleChanged: flick.ensureVisible(cursorRectangle)
                }
            }

            Label {
                x: Theme.paddingMedium
                y: divider.y + divider.height + Theme.paddingMedium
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
