// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The chats of one team, in the sections Unreads, Public channels, Private
// channels and Direct messages, with unread counts. Tapping one marks it as
// viewed and opens its chat history (ChatPage). The search field on top
// filters the chats by name (channelsModel.filter), all direct messages
// included. It stays outside the list, so updating the list never takes
// the keyboard away. The pulley menu has About me (AboutMePage).
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string teamId
    property string teamName

    function openChat(channelId, channelName, channelType) {
        channelsModel.markViewed(channelId)
        pageStack.push(Qt.resolvedUrl("ChatPage.qml"),
                       { channelId: channelId, channelName: channelName, channelType: channelType })
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: channelsModel.load(teamId)
    // Back from a chat: it is read now, so it leaves Unreads.
    onStatusChanged: {
        if (status === PageStatus.Active)
            channelsModel.reorder()
    }

    // Live: while the list is on screen and the app in front, the unread
    // counts and new chats are fetched every few seconds - at once when the
    // list or the app comes back.
    Timer {
        interval: 10000
        repeat: true
        triggeredOnStart: true
        running: page.status === PageStatus.Active && Qt.application.active
        onTriggered: channelsModel.refresh()
    }

    Column {
        id: topColumn

        width: parent.width

        PageHeader {
            title: page.teamName
            description: session.accountSiteName
        }

        SearchField {
            id: searchField

            width: parent.width
            placeholderText: qsTr("Search channels and people")
            inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
            EnterKey.iconSource: "image://theme/icon-m-enter-close"
            EnterKey.onClicked: focus = false
            onTextChanged: channelsModel.filter = text
        }
    }

    SilicaListView {
        id: listView

        anchors {
            top: topColumn.bottom
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        clip: true
        model: channelsModel

        PullDownMenu {
            busy: channelsModel.busy

            MenuItem {
                text: qsTr("About me")
                onClicked: pageStack.push(Qt.resolvedUrl("AboutMePage.qml"))
            }

            MenuItem {
                text: qsTr("Refresh")
                onClicked: channelsModel.load(page.teamId)
            }
        }

        section {
            property: "section"
            delegate: SectionHeader {
                text: section
            }
        }

        delegate: ChannelDelegate {
            displayName: model.displayName
            type: model.type
            avatarUrl: model.avatarUrl
            unreadCount: model.unreadCount
            mentionCount: model.mentionCount
            onClicked: {
                searchField.focus = false
                page.openChat(model.channelId, model.displayName, model.type)
            }
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !channelsModel.busy && searchField.text.length > 0
            text: qsTr("No chats found")
            hintText: qsTr("No channel or direct message has a name with \"%1\".").arg(searchField.text)
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !channelsModel.busy && searchField.text.length === 0
            text: channelsModel.errorText.length > 0 ? qsTr("Could not load chats")
                                                     : qsTr("No chats")
            hintText: channelsModel.errorText.length > 0 ? channelsModel.errorText
                                                         : qsTr("You have not joined any channels in this team yet.")
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: channelsModel.busy && listView.count === 0
    }
}
