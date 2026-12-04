// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The latest messages of a channel or direct message, newest at the bottom,
// as chat bubbles (PostDelegate), with a Markdown composer below them.
// Swipe left for ChannelInfoPage. Push up at the newest message for the
// menu: "Send media or file" (the system picker) and "Take a photo or video"
// (ProCam when installed, else the Sailfish OS camera; see CameraLauncher).
// Picked files and what the camera saved are uploaded at once but only
// shown as thumbnails above the composer (AttachmentQueue); they go out
// with the text when the user presses Send.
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

    allowedOrientations: Orientation.All
    Component.onCompleted: {
        postsModel.load(channelId)
        attachments.reset(channelId)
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
            bottom: composer.top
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

        PushUpMenu {
            busy: attachments.uploading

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

    // Sets the composer off from the messages, in dark and light ambiences.
    Rectangle {
        anchors {
            top: composer.top
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        color: Theme.rgba(Theme.highlightDimmerColor, 0.6)

        Rectangle {
            width: parent.width
            height: 1
            color: Theme.rgba(Theme.primaryColor, 0.2)
        }
    }

    Column {
        id: composer

        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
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

        ChatComposer {
            id: chatComposer

            width: parent.width
            busy: postsModel.sending
            hasAttachments: attachments.ready
            attachmentsBusy: attachments.uploading
            previewHtml: previewing ? postsModel.render(text) : ""
            onSendRequested: postsModel.send(text, attachments.fileIds())
        }
    }

    Connections {
        target: attachments
        onFailed: page.notice = message
    }

    Connections {
        target: cameraLauncher
        onFailed: page.notice = message
        onCapturesFound: attachments.add(files)
    }

    Connections {
        target: postsModel
        onSent: {
            chatComposer.clear()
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
