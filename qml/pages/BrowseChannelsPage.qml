// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The public channels of a team (channelDirectory), by name, with their
// purpose; the search field asks the server. A channel the user is in is
// marked Joined and opens at a tap; tapping another one joins it
// (channelActions) and opens it. The pull-down menu creates a channel
// (CreateChannelPage).
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string teamId
    property string words
    property string notice
    property bool asked

    function find() {
        channelDirectory.search(words, teamId)
    }

    function use(channelId, displayName) {
        notice = ""
        if (channelsModel.hasChannel(channelId)) {
            open(channelId, displayName, "O")
            return
        }
        asked = true
        channelActions.join(channelId, displayName)
    }

    function open(channelId, displayName, type) {
        asked = false
        channelsModel.refresh()
        pageStack.replace(Qt.resolvedUrl("ChatPage.qml"),
                          { channelId: channelId, channelName: displayName, channelType: type,
                            teamId: teamId })
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: {
        channelDirectory.clear()
        find()
    }
    Component.onDestruction: {
        if (asked && channelActions.busy)
            channelActions.cancel()
    }

    Timer {
        id: searchTimer

        interval: 300
        onTriggered: page.find()
    }

    Connections {
        target: channelActions
        onOpened: if (page.asked) page.open(channelId, displayName, type)
        onFailed: {
            if (page.asked)
                page.notice = message
            page.asked = false
        }
    }

    SilicaListView {
        id: listView

        anchors.fill: parent
        model: channelDirectory

        PullDownMenu {
            MenuItem {
                text: qsTr("Create channel")
                onClicked: pageStack.push(Qt.resolvedUrl("CreateChannelPage.qml"),
                                          { teamId: page.teamId })
            }
        }

        header: Column {
            width: listView.width

            PageHeader {
                title: qsTr("Browse channels")
            }

            SearchField {
                width: parent.width
                placeholderText: qsTr("Search channels")
                onTextChanged: {
                    page.words = text
                    searchTimer.restart()
                }
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: page.notice
            }
        }

        delegate: ChannelEntryDelegate {
            title: model.displayName
            description: model.purpose
            joined: channelsModel.count >= 0 && channelsModel.hasChannel(model.channelId)
            enabled: !channelActions.busy
            onClicked: page.use(model.channelId, model.displayName)
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !channelDirectory.busy
            text: channelDirectory.errorText.length > 0 ? qsTr("Could not load the channels")
                                                        : qsTr("No channels found")
            hintText: channelDirectory.errorText.length > 0
                      ? channelDirectory.errorText
                      : qsTr("Pull down to create a channel.")
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: (channelDirectory.busy && listView.count === 0) || channelActions.busy
    }
}
