// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The chats of one team, in the sections Public channels, Private channels
// and Direct messages. Tapping one opens its chat history (ChatPage).
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string teamId
    property string teamName

    allowedOrientations: Orientation.All
    Component.onCompleted: channelsModel.load(teamId)

    SilicaListView {
        id: listView

        anchors.fill: parent
        model: channelsModel

        header: PageHeader {
            title: page.teamName
            description: session.siteName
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
            onClicked: pageStack.push(Qt.resolvedUrl("ChatPage.qml"),
                                      { channelId: model.channelId, channelName: model.displayName })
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
