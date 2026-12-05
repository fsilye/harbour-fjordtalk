// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Unified Unreads: the unread chats of all servers the user is logged in
// to, in the sections Public channels, Private channels and Direct
// messages, each with its server and team. When turned on in Settings it is
// the first page, to the left of Servers and Teams. Tapping a chat opens it
// on its server (harbour-fjordtalk.qml, unifiedUnreads.openRequested).
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    objectName: "unifiedUnreadsPage" // harbour-fjordtalk.qml finds it for the cover
    allowedOrientations: Orientation.All
    onStatusChanged: {
        if (status === PageStatus.Active)
            unifiedUnreads.reload()
    }

    SilicaListView {
        id: listView

        anchors.fill: parent
        model: unifiedUnreads

        header: PageHeader {
            title: qsTr("Unreads")
            description: qsTr("All servers")
        }

        PullDownMenu {
            busy: unifiedUnreads.busy

            MenuItem {
                text: qsTr("Settings")
                onClicked: pageStack.push(Qt.resolvedUrl("SettingsPage.qml"))
            }

            MenuItem {
                text: qsTr("Refresh")
                onClicked: unifiedUnreads.reload()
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
            subtitle: model.place
            unreadCount: model.unreadCount
            mentionCount: model.mentionCount
            onClicked: unifiedUnreads.requestOpen(model.accountId, model.channelId)
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !unifiedUnreads.busy
            text: qsTr("No unread messages")
            hintText: qsTr("You are all caught up on all your servers.")
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: unifiedUnreads.busy && listView.count === 0
    }
}
