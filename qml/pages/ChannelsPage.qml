// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The chats of one team, in the sections Drafts (with the start of the unsent
// message), Unreads, Public channels, Private channels and Direct messages,
// with unread counts. Tapping one marks it as
// viewed and opens its chat history (ChatPage). The search field on top
// filters the chats by name (channelsModel.filter), all direct messages
// included; the search button next to it opens or closes the keyboard
// (SearchBar). It is in the list header, below the pulley menu, which has
// About me (AboutMePage).
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string teamId
    property string teamName
    // What is typed in the search bar (in the list header).
    property string searchText

    signal closeSearchKeyboard()

    function openChat(channelId, channelName, channelType) {
        channelsModel.markViewed(channelId)
        pageStack.push(Qt.resolvedUrl("ChatPage.qml"),
                       { channelId: channelId, channelName: channelName, channelType: channelType })
    }

    objectName: "channelsPage" // ChannelInfoPage comes back here after a conversion
    allowedOrientations: Orientation.All
    Component.onCompleted: channelsModel.load(teamId)
    // Back from a chat: it is read now, so it leaves Unreads, and it may have
    // a draft now.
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

        // The header is made once and kept when the model resets, so the
        // keyboard stays while the list filters.
        header: Column {
            width: listView.width

            PageHeader {
                title: page.teamName
                description: session.accountSiteName
            }

            SearchBar {
                id: searchBar

                width: parent.width
                placeholderText: qsTr("Search channels and people")
                onTextChanged: {
                    page.searchText = text
                    channelsModel.filter = text
                }

                Connections {
                    target: page
                    onCloseSearchKeyboard: searchBar.closeKeyboard()
                }
            }
        }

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
            subtitle: model.draft
            unreadCount: model.unreadCount
            mentionCount: model.mentionCount
            onClicked: {
                page.closeSearchKeyboard()
                page.openChat(model.channelId, model.displayName, model.type)
            }
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !channelsModel.busy && page.searchText.length > 0
            text: qsTr("No chats found")
            hintText: qsTr("No channel or direct message has a name with \"%1\".").arg(page.searchText)
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !channelsModel.busy && page.searchText.length === 0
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
