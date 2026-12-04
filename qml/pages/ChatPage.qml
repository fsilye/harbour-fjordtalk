// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The latest messages of a channel or direct message, newest at the bottom,
// as chat bubbles (PostDelegate), with a Markdown composer below them.
// Swipe left for ChannelInfoPage. Push up at the newest message for the
// menu: "Send media or file" (the system picker) and "Take a photo or video"
// (ProCam when installed, else the Sailfish OS camera; see CameraLauncher).
// What the camera saved is sent to this chat on returning, after a
// remorse timer that lets the user cancel.
import QtQuick 2.0
import Sailfish.Silica 1.0
import Sailfish.Pickers 1.0
import "../components"

Page {
    id: page

    property string channelId
    property string channelName
    property string channelType
    property string cameraError

    function attachInfoPage() {
        pageStack.pushAttached(Qt.resolvedUrl("ChannelInfoPage.qml"),
                               { channelId: channelId, channelName: channelName,
                                 channelType: channelType })
    }

    function sendSelected(content) {
        var files = []
        for (var i = 0; i < content.count; ++i)
            files.push(content.get(i).url.toString())
        postsModel.sendFiles(files)
    }

    function sendCaptures(files) {
        var text = files.length === 1 ? qsTr("Sending the photo or video")
                                       : qsTr("Sending %1 photos or videos").arg(files.length)
        Remorse.popupAction(page, text, function() { postsModel.sendFiles(files) })
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: postsModel.load(channelId)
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
            busy: postsModel.uploading

            MenuItem {
                text: qsTr("Take a photo or video")
                onClicked: {
                    page.cameraError = ""
                    cameraLauncher.openCamera()
                }
            }

            MenuItem {
                text: qsTr("Send media or file")
                enabled: !postsModel.uploading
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

        Row {
            x: Theme.horizontalPageMargin
            height: visible ? implicitHeight + Theme.paddingSmall : 0
            spacing: Theme.paddingMedium
            visible: postsModel.uploading

            BusyIndicator {
                anchors.verticalCenter: parent.verticalCenter
                size: BusyIndicatorSize.ExtraSmall
                running: parent.visible
            }

            Label {
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Sending files...")
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryHighlightColor
            }
        }

        ErrorLabel {
            x: Theme.horizontalPageMargin
            width: parent.width - 2 * Theme.horizontalPageMargin
            text: page.cameraError.length > 0 ? page.cameraError
                                              : listView.count > 0 ? postsModel.errorText : ""
        }

        ChatComposer {
            id: chatComposer

            width: parent.width
            busy: postsModel.sending
            previewHtml: previewing ? postsModel.render(text) : ""
            onSendRequested: postsModel.send(text)
        }
    }

    Connections {
        target: cameraLauncher
        onFailed: page.cameraError = message
        onCapturesFound: page.sendCaptures(files)
    }

    Connections {
        target: postsModel
        onSent: chatComposer.clear()
    }

    // Sailfish OS' own picker: browse pictures and videos (and other
    // content) and pick one or more.
    Component {
        id: mediaPicker

        MultiContentPickerDialog {
            title: qsTr("Send media or file")
            onAccepted: page.sendSelected(selectedContent)
        }
    }
}
