// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Another user's profile (userProfile): picture, username, full name,
// nickname, position and their local time (PersonDetails), opened by
// tapping a name or profile picture in a chat or a member in
// ChannelInfoPage. "Send message" opens the direct message with them,
// started first when there is none (chatStarter). Not on the user's own
// profile. Shared files are only shown in a direct message's info page.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string userId
    property string teamId
    property bool asked // a direct message is being started from here
    property string notice
    property date now: new Date()
    readonly property var details: userProfile.details
    readonly property bool loaded: details.userId === userId && !!details.username

    function sendMessage() {
        notice = ""
        var channelId = channelsModel.directChannelWith(userId)
        if (channelId.length > 0) {
            open(channelId, details.username, "D")
            return
        }
        asked = true
        chatStarter.start([userId])
    }

    function open(channelId, name, type) {
        asked = false
        channelsModel.refresh()
        pageStack.push(Qt.resolvedUrl("ChatPage.qml"),
                       { channelId: channelId, channelName: name, channelType: type,
                         teamId: teamId })
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: userProfile.load(userId)
    // Back from another profile: userProfile tells about that one now.
    onStatusChanged: {
        if (status === PageStatus.Activating && details.userId !== userId)
            userProfile.load(userId)
    }
    Component.onDestruction: {
        if (asked && chatStarter.busy)
            chatStarter.cancel()
    }

    Connections {
        target: chatStarter
        onStarted: if (page.asked) page.open(channelId, name, type)
        onFailed: {
            if (page.asked)
                page.notice = message
            page.asked = false
        }
    }

    // The local time, kept current while the page is shown.
    Timer {
        interval: 30000
        repeat: true
        running: page.status === PageStatus.Active && Qt.application.active
        onTriggered: page.now = new Date()
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: page.loaded ? (page.details.fullName || page.details.username) : ""
                description: page.loaded && page.details.self ? qsTr("You") : ""
            }

            PersonDetails {
                width: parent.width
                details: page.loaded ? page.details : ({})
                status: page.loaded && !!page.details.userId && userStatuses.revision >= 0
                        ? userStatuses.track(page.details.userId) : ""
                localTime: page.loaded && page.now
                           ? userProfile.localTime(page.details.timeZone || "") : ""
                visible: page.loaded
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Send message")
                enabled: !chatStarter.busy
                visible: page.loaded && !page.details.self
                onClicked: page.sendMessage()
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: page.notice.length > 0 ? page.notice : userProfile.errorText
            }
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: userProfile.busy || (page.asked && chatStarter.busy)
    }
}
