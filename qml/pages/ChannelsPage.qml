// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The chats of one team, in the sections Unreads, Public channels, Private
// channels and Direct messages, with unread counts. Tapping one marks it as
// viewed and opens its chat history (ChatPage).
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

    SilicaListView {
        id: listView

        anchors.fill: parent
        model: channelsModel

        header: PageHeader {
            title: page.teamName
            description: session.accountSiteName
        }

        PullDownMenu {
            busy: channelsModel.busy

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
            onClicked: page.openChat(model.channelId, model.displayName, model.type)
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !channelsModel.busy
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
