// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    ChatComposer - writes a chat message in Markdown: a text area, a
    MarkdownToolbar, a Preview/Edit toggle and a Send button. It does not
    send anything itself; it emits sendRequested() and the page decides.

    Properties:
        text (string)        - the message being written.
        previewHtml (string) - the message as StyledText, shown in preview
                               mode; bind it to a Markdown renderer.
        busy (bool)          - a message is being sent; disables sending.
        hasAttachments (bool) - files are ready to go along; the message
                               may then be sent without text.
        attachmentsBusy (bool) - files are still uploading; disables sending.
        previewing (bool)    - showing the preview instead of the editor.

    Signals:
        sendRequested(string text)

    Functions:
        clear() - empties the message and returns to editing.

    Example:
        ChatComposer {
            width: parent.width
            previewHtml: renderer.render(text)
            onSendRequested: backend.send(text)
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Column {
    id: root

    property alias text: editor.text
    property string previewHtml
    property bool busy
    property bool hasAttachments
    property bool attachmentsBusy
    property bool previewing

    readonly property bool canSend: !busy && !attachmentsBusy
                                    && (text.trim().length > 0 || hasAttachments)

    signal sendRequested(string text)

    function clear() {
        editor.text = ""
        previewing = false
    }

    function send() {
        if (canSend)
            sendRequested(text)
    }

    Label {
        x: Theme.horizontalPageMargin
        width: parent.width - 2 * Theme.horizontalPageMargin
        height: Math.max(implicitHeight, editor.height)
        text: root.previewHtml
        textFormat: Text.StyledText
        wrapMode: Text.Wrap
        linkColor: Theme.highlightColor
        visible: root.previewing
    }

    TextArea {
        id: editor

        width: parent.width
        placeholderText: qsTr("Write a message")
        label: qsTr("Markdown: **bold**, _italic_, `code`")
        visible: !root.previewing
    }

    Item {
        width: parent.width
        height: Math.max(toolbar.height, sendButton.height)

        MarkdownToolbar {
            id: toolbar

            editor: editor
            enabled: !root.previewing
            opacity: enabled ? 1.0 : Theme.opacityLow

            anchors {
                left: parent.left
                leftMargin: Theme.paddingSmall
                right: previewButton.left
                verticalCenter: parent.verticalCenter
            }
        }

        Button {
            id: previewButton

            preferredWidth: Theme.buttonWidthExtraSmall || Theme.buttonWidthSmall
            text: root.previewing ? qsTr("Edit") : qsTr("Preview")
            onClicked: root.previewing = !root.previewing

            anchors {
                right: sendButton.left
                rightMargin: Theme.paddingSmall
                verticalCenter: parent.verticalCenter
            }
        }

        Button {
            id: sendButton

            preferredWidth: Theme.buttonWidthExtraSmall || Theme.buttonWidthSmall
            text: qsTr("Send")
            enabled: root.canSend
            onClicked: root.send()

            anchors {
                right: parent.right
                rightMargin: Theme.horizontalPageMargin
                verticalCenter: parent.verticalCenter
            }
        }
    }
}
