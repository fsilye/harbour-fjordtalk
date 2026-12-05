// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The latest messages of a channel or direct message, newest at the bottom,
// as chat bubbles (PostDelegate). Below them the message input (ChatInput):
// a three-line text box with a send button, or the rich text editor. Swipe
// left for ChannelInfoPage. Push up on the input area for the menu at the
// very bottom of the screen: the rich text editor on/off, "Take a photo or
// video" (ProCam or the Sailfish OS camera; CameraLauncher) and "Send media
// or file" (the system picker). Files are uploaded at once but wait as
// thumbnails above the input (AttachmentQueue) and go out with the text on
// Send.
import QtQuick 2.0
import Sailfish.Silica 1.0
import Sailfish.Pickers 1.0
import "../components"

Page {
    id: page

    property string channelId
    property string channelName
    property string channelType
    property string notice // camera or upload problems

    function attachInfoPage() {
        pageStack.pushAttached(Qt.resolvedUrl("ChannelInfoPage.qml"),
                               { channelId: channelId, channelName: channelName,
                                 channelType: channelType })
    }

    function attachSelected(content) {
        var files = []
        for (var i = 0; i < content.count; ++i)
            files.push(content.get(i).url.toString())
        attachments.add(files)
    }

    function askForEmoji() {
        var picker = pageStack.push(Qt.resolvedUrl("EmojiPickerPage.qml"))
        picker.picked.connect(chatInput.insertText)
    }

    function askForLink() {
        var dialog = pageStack.push(Qt.resolvedUrl("LinkDialog.qml"))
        dialog.accepted.connect(function() { chatInput.insertLink(dialog.url, dialog.linkText) })
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: {
        postsModel.load(channelId)
        attachments.reset(channelId)
        chatInput.setRich(settings.richTextEditor)
    }
    Component.onDestruction: cameraLauncher.stopWaiting()
    onStatusChanged: {
        if (status === PageStatus.Active && !canNavigateForward)
            attachInfoPage()
    }

    PageHeader {
        id: header

        title: page.channelName
    }

    SilicaListView {
        id: listView

        anchors {
            top: header.bottom
            left: parent.left
            right: parent.right
            bottom: inputArea.top
        }
        clip: true
        model: postsModel
        // Row 0 is the newest message; it sits at the bottom.
        verticalLayoutDirection: ListView.BottomToTop

        PullDownMenu {
            busy: postsModel.busy

            MenuItem {
                text: qsTr("Refresh")
                onClicked: postsModel.load(page.channelId)
            }
        }

        delegate: PostDelegate {
            author: model.author
            avatarUrl: model.avatarUrl
            html: model.html
            files: model.files
            createdAt: model.createdAt
            own: model.own
            system: model.system
            dayStart: model.dayStart
            groupStart: model.groupStart
            groupEnd: model.groupEnd
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !postsModel.busy
            text: postsModel.errorText.length > 0 ? qsTr("Could not load messages")
                                                  : qsTr("No messages yet")
            hintText: postsModel.errorText.length > 0 ? postsModel.errorText
                                                      : qsTr("Write the first message below.")
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: listView
        size: BusyIndicatorSize.Large
        running: postsModel.busy && listView.count === 0
    }

    // The input area. Pushing it up opens the menu below it, at the very
    // bottom of the screen.
    SilicaFlickable {
        id: inputArea

        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        height: inputColumn.height
        contentHeight: height

        Rectangle {
            anchors.fill: parent
            color: Theme.rgba(Theme.highlightDimmerColor, 0.6)

            Rectangle {
                width: parent.width
                height: 1
                color: Theme.rgba(Theme.primaryColor, 0.2)
            }
        }

        Column {
            id: inputColumn

            width: parent.width
            spacing: Theme.paddingSmall

            Item {
                width: parent.width
                height: Theme.paddingSmall
            }

            AttachmentStrip {
                width: parent.width
                model: attachments
                visible: attachments.count > 0
                onRemoveRequested: attachments.remove(key)
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: page.notice.length > 0 ? page.notice
                                             : listView.count > 0 ? postsModel.errorText : ""
            }

            ChatInput {
                id: chatInput

                width: parent.width
                busy: postsModel.sending
                hasAttachments: attachments.ready
                attachmentsBusy: attachments.uploading
                onSendRequested: postsModel.send(text, attachments.fileIds())
                onLinkRequested: page.askForLink()
                onEmojiRequested: page.askForEmoji()
            }

            Item {
                width: parent.width
                height: Theme.paddingSmall
            }
        }

        PushUpMenu {
            busy: attachments.uploading

            MenuItem {
                text: settings.richTextEditor ? qsTr("Simple text editor") : qsTr("Rich text editor")
                onClicked: settings.richTextEditor = !settings.richTextEditor
            }

            MenuItem {
                text: qsTr("Take a photo or video")
                onClicked: {
                    page.notice = ""
                    cameraLauncher.openCamera()
                }
            }

            MenuItem {
                text: qsTr("Send media or file")
                enabled: attachments.count < 10
                onClicked: pageStack.push(mediaPicker)
            }
        }
    }

    Connections {
        target: attachments
        onFailed: page.notice = message
    }

    Connections {
        target: settings
        onRichTextEditorChanged: chatInput.setRich(settings.richTextEditor)
    }

    Connections {
        target: cameraLauncher
        onFailed: page.notice = message
        onCapturesFound: attachments.add(files)
    }

    Connections {
        target: postsModel
        onSent: {
            chatInput.clear()
            attachments.clear()
            page.notice = ""
        }
    }

    // Sailfish OS' own picker: browse pictures and videos (and other
    // content) and pick one or more.
    Component {
        id: mediaPicker

        MultiContentPickerDialog {
            title: qsTr("Send media or file")
            onAccepted: page.attachSelected(selectedContent)
        }
    }
}
