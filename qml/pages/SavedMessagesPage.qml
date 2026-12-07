// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The messages the user has saved on the active server (savedMessages),
// from the pulley menus of Teams and of the chat list. Tapping one opens its
// chat with the message in view; holding it opens a menu to remove it.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    // The message whose menu is open: { postId, postAt, author, snippet,
    // channelId, channelName, channelType }.
    property var menuMessage: null

    function openMessage(message) {
        channelsModel.markViewed(message.channelId)
        pageStack.push(Qt.resolvedUrl("ChatPage.qml"),
                       { channelId: message.channelId, channelName: message.channelName,
                         channelType: message.channelType, focusPostId: message.postId,
                         focusAt: message.postAt })
    }

    function showMenu(message) {
        menuMessage = message
        messageMenu.open()
    }

    function runAction(index) {
        if (index === 0)
            openMessage(menuMessage)
        else
            savedPosts.setSaved(menuMessage.postId, false)
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: savedMessages.load()
    Component.onDestruction: savedMessages.clear()

    SilicaListView {
        id: listView

        anchors.fill: parent
        model: savedMessages

        header: PageHeader {
            title: qsTr("Saved messages")
            description: session.accountSiteName
        }

        PullDownMenu {
            busy: savedMessages.busy

            MenuItem {
                text: qsTr("Refresh")
                onClicked: savedMessages.load()
            }
        }

        delegate: SavedMessageDelegate {
            function message() {
                return { postId: model.postId, postAt: model.postAt, author: model.author,
                         snippet: model.snippet, channelId: model.channelId,
                         channelName: model.channelName, channelType: model.channelType }
            }

            author: model.author
            channelName: model.channelName
            html: model.html
            fileNames: model.fileNames
            createdAt: model.createdAt
            onClicked: page.openMessage(message())
            onPressAndHold: page.showMenu(message())
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !savedMessages.busy
            text: savedMessages.errorText.length > 0 ? qsTr("Could not load the saved messages")
                                                     : qsTr("No saved messages")
            hintText: savedMessages.errorText.length > 0
                      ? savedMessages.errorText
                      : qsTr("Tap a message in a chat and choose Save message.")
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: savedMessages.busy && listView.count === 0
    }

    // The menu of a message that was held.
    ActionSheet {
        id: messageMenu

        anchors.fill: parent
        title: page.menuMessage ? page.menuMessage.author : ""
        subtitle: page.menuMessage ? page.menuMessage.snippet : ""
        actions: [qsTr("Show in chat"), qsTr("Remove from saved messages")]
        onTriggered: page.runAction(index)
    }
}
