// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Changes the text of a message the user has sent (Markdown, as written).
// The page stays until the server has saved it, so a refusal (for instance
// when the server's time limit for editing is over) does not lose the text.
// Going back without saving leaves the message as it was. A page of its own
// keeps it apart from the chat's draft.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property var posts: postsModel // the model the message is in
    property string postId
    property string message
    property bool hasFiles // the text may then be empty
    property bool saving
    property string errorText

    function save() {
        Qt.inputMethod.commit() // the word the keyboard holds back
        var text = textArea.text
        if (text === message) {
            pageStack.pop()
            return
        }
        if (text.trim().length === 0 && !hasFiles) {
            errorText = qsTr("The message is empty. To remove it, choose Delete in its menu.")
            return
        }
        errorText = ""
        saving = true
        posts.edit(postId, text)
    }

    allowedOrientations: Orientation.All
    backNavigation: !saving
    Component.onCompleted: {
        textArea.text = message
        textArea.cursorPosition = message.length
        textArea.forceActiveFocus()
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: qsTr("Edit message")
            }

            TextArea {
                id: textArea

                width: parent.width
                label: qsTr("Message")
                placeholderText: qsTr("Message")
                readOnly: page.saving
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: page.errorText
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                preferredWidth: Theme.buttonWidthLarge
                text: qsTr("Save")
                enabled: !page.saving
                onClicked: page.save()
            }

            BusyIndicator {
                anchors.horizontalCenter: parent.horizontalCenter
                size: BusyIndicatorSize.Medium
                running: page.saving
                visible: running
            }
        }

        VerticalScrollDecorator {}
    }

    Connections {
        target: page.posts
        onEdited: {
            if (postId === page.postId)
                pageStack.pop()
        }
        onEditFailed: {
            page.saving = false
            page.errorText = qsTr("Could not save the change: %1").arg(message)
        }
    }
}
