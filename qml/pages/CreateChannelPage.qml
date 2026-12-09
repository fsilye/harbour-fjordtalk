// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Creates a public or private channel in a team (channelActions): its name,
// a purpose if you like, and whether it is private. The address is made from
// the name. When it is made, its chat takes the place of this page and the
// one it came from (BrowseChannelsPage), above the chat list; when the
// server refuses (a name in use, no permission), the reason is shown and
// what was written stays.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string teamId
    property string notice
    property bool asked

    function create() {
        notice = ""
        asked = true
        channelActions.create(teamId, nameField.text, purposeArea.text, privateSwitch.checked)
    }

    function open(channelId, displayName, type) {
        asked = false
        channelsModel.refresh()
        var chat = { channelId: channelId, channelName: displayName, channelType: type,
                     teamId: teamId }
        var list = pageStack.find(function(p) { return p.objectName === "channelsPage" })
        if (list)
            pageStack.replaceAbove(list, Qt.resolvedUrl("ChatPage.qml"), chat)
        else
            pageStack.replace(Qt.resolvedUrl("ChatPage.qml"), chat)
    }

    allowedOrientations: Orientation.All
    Component.onDestruction: {
        if (asked && channelActions.busy)
            channelActions.cancel()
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

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: qsTr("Create channel")
            }

            TextField {
                id: nameField

                width: parent.width
                label: qsTr("Name")
                placeholderText: qsTr("Name")
                focus: true
            }

            TextArea {
                id: purposeArea

                width: parent.width
                label: qsTr("Purpose")
                placeholderText: qsTr("Purpose, if you like")
            }

            TextSwitch {
                id: privateSwitch

                text: qsTr("Private channel")
                description: checked
                             ? qsTr("Only people who are added can see it and join.")
                             : qsTr("Everyone in the team can find it and join.")
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: page.notice
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Create")
                enabled: nameField.text.trim().length > 0 && !channelActions.busy
                onClicked: page.create()
            }
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: channelActions.busy
    }
}
