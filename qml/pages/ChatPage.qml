// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The latest messages of a channel or direct message, newest at the bottom,
// as chat bubbles (PostDelegate), with a Markdown composer below them.
// Swipe left for ChannelInfoPage.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string channelId
    property string channelName
    property string channelType

    function attachInfoPage() {
        pageStack.pushAttached(Qt.resolvedUrl("ChannelInfoPage.qml"),
                               { channelId: channelId, channelName: channelName,
                                 channelType: channelType })
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: postsModel.load(channelId)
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

        delegate: PostDelegate {
            author: model.author
            avatarUrl: model.avatarUrl
            html: model.html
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

        ErrorLabel {
            x: Theme.horizontalPageMargin
            width: parent.width - 2 * Theme.horizontalPageMargin
            text: listView.count > 0 ? postsModel.errorText : ""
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
        target: postsModel
        onSent: chatComposer.clear()
    }
}
