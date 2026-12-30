// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The call page (0.49, mockup K2 of 2026-12-29): who is in the call, with
// a green ring around whoever speaks and a crossed-out microphone for
// whoever is muted, how long it has lasted, and Mute and Leave below. The
// call itself runs in CallEngine (qml/call), in the app window, and is
// seen here as calls.current: leaving this page leaves the call going on,
// with the green bar on top of the other pages (CallBar).
//
// Held to the ear, the proximity sensor covers the page in black and takes
// no taps, so the cheek does not mute or leave the call; the screen stays
// on meanwhile, as the phone app's does not go off either. Holding a finger
// on the black cover for a moment lifts it for 15 seconds, in case the
// sensor does not say when the phone leaves the ear.
//
// The pull-down menu has the test report of the 0.48 stop point, for the
// longer test (docs/CALLS-TEST-0.48.md).
//
// In the call (0.51, as Mattermost Mobile): Hand up and React (six quick
// emoji) below, raised hands and reactions on the tiles, a red line while
// the call is recorded or transcribed, and live captions at the bottom.
// The host taps a person for Mute, Lower hand, Make host and Remove, and
// has Mute everyone else and End the call for everyone in the pull-down
// menu.
//
// Video (0.52): someone's screen share, else another person's camera, is
// shown under the header (16:9), and over the whole page with the phone
// turned; pinch to zoom. The picture is CallEngine's web view, which this
// page places through calls.videoArea; it goes away while the page is not
// in front or the phone is at the ear. In a direct message, when the
// server has EnableVideo, Camera turns the user's own camera on (front or
// back). The host can stop someone's screen share.
import QtQuick 2.0
import Sailfish.Silica 1.0
import QtSensors 5.0
import Nemo.KeepAlive 1.2
import "../components"

Page {
    id: page

    objectName: "callPage"
    readonly property var call: calls.current
    readonly property bool hasCall: call.channelId !== undefined
    readonly property var people: call.people || []
    // The person the host tapped: their session id.
    property string chosenSession
    readonly property var chosen: {
        for (var i = 0; i < people.length; i++) {
            if (people[i].session === chosenSession)
                return people[i]
        }
        return null
    }
    property bool picking // the reaction row is open
    readonly property bool hasVideo: call.inCall === true
                                     && ((call.video || "") !== "" || call.camera === "on")
    readonly property bool fullVideo: hasVideo && isLandscape
    readonly property bool videoInFront: hasVideo && status === PageStatus.Active
                                         && !near && !pageStack.busy && Qt.application.active

    // Tells CallEngine where to show the video, in scene coordinates.
    function placeVideo() {
        if (!videoInFront) {
            if (calls.videoArea.width > 0)
                calls.videoArea = Qt.rect(0, 0, 0, 0)
            return
        }
        var target = fullVideo ? fullVideoArea : inlineVideo
        var a = target.mapToItem(null, 0, 0)
        var b = target.mapToItem(null, target.width, target.height)
        calls.videoArea = Qt.rect(Math.min(a.x, b.x), Math.min(a.y, b.y),
                                  Math.abs(b.x - a.x), Math.abs(b.y - a.y))
    }

    function videoText() {
        var name = call.videoName || ""
        if (call.video === "screen")
            return qsTr("%1 is sharing the screen").arg(name)
        if (call.video === "camera")
            return qsTr("Camera of %1").arg(name)
        return qsTr("Your camera")
    }

    // The quick reactions: name, unified code points, the emoji.
    readonly property var quickReactions: [
        ["+1", "1f44d", "\ud83d\udc4d"],
        ["heart", "2764-fe0f", "\u2764\ufe0f"],
        ["joy", "1f602", "\ud83d\ude02"],
        ["clap", "1f44f", "\ud83d\udc4f"],
        ["tada", "1f389", "\ud83c\udf89"],
        ["open_mouth", "1f62e", "\ud83d\ude2e"]
    ]

    function reactionOf(userId) {
        var list = call.reactions || []
        for (var i = list.length - 1; i >= 0; i--) {
            if (list[i].user === userId)
                return list[i].literal
        }
        return ""
    }

    function jobsText() {
        var parts = []
        if (call.recording)
            parts.push(qsTr("Recording"))
        if (call.transcribing)
            parts.push(qsTr("Transcribing"))
        if (call.captioning)
            parts.push(qsTr("Live captions"))
        return parts.join(" · ")
    }
    // The last reading said "near" (set in ProximitySensor's handler, and
    // forgotten whenever the sensor stops or starts again: a stopped sensor
    // keeps its last reading, and the black cover stayed after the call in
    // 0.50). Holding a finger on the black cover lifts it for a while.
    property bool sensorNear
    property bool woken
    readonly property bool near: proximity.active && sensorNear && !woken
    // No notifications for the chat of the call while this page is shown.
    readonly property string shownChannelId: call.channelId || ""

    function clock(s) {
        s = s || 0
        var h = Math.floor(s / 3600)
        var m = Math.floor(s / 60) % 60
        var r = s % 60
        return (h > 0 ? h + ":" + (m < 10 ? "0" : "") : "") + m + ":" + (r < 10 ? "0" : "") + r
    }

    function phaseText() {
        if (call.endText)
            return call.endText
        switch (call.phase) {
        case "starting":
        case "ready":
        case "connecting": return qsTr("Joining the call")
        case "reconnecting": return qsTr("Connecting again")
        case "connected": return qsTr("Call · %1").arg(clock(call.seconds))
        }
        return ""
    }

    allowedOrientations: Orientation.All

    onVideoInFrontChanged: placeVideo()
    onFullVideoChanged: placeVideo()
    Component.onDestruction: calls.videoArea = Qt.rect(0, 0, 0, 0)

    // Follows scrolling and turning.
    Timer {
        interval: 150
        repeat: true
        running: page.videoInFront
        onTriggered: page.placeVideo()
    }

    SilicaFlickable {
        id: flickable

        anchors.fill: parent
        visible: !page.fullVideo
        contentHeight: column.height + buttons.height + picker.height + 4 * Theme.paddingLarge

        PullDownMenu {
            MenuItem {
                text: qsTr("End the call for everyone")
                visible: page.call.isHost === true && page.call.inCall === true
                onClicked: remorse.execute(qsTr("Ending the call"), function() {
                    calls.hostAction(page.call.channelId, "end", "", "")
                })
            }
            MenuItem {
                text: qsTr("Mute everyone else")
                visible: page.call.isHost === true && page.call.inCall === true
                onClicked: calls.hostAction(page.call.channelId, "mute-others", "", "")
            }
            MenuItem {
                text: qsTr("Copy the test report")
                visible: page.hasCall
                onClicked: calls.makeReport(false)
            }
            MenuItem {
                text: qsTr("Save the test report in Documents")
                visible: page.hasCall
                onClicked: calls.makeReport(true)
            }
        }

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingLarge

            PageHeader {
                title: page.call.channelName || ""
                description: page.phaseText()
            }

            // Recording, transcription, live captions.
            Row {
                x: Theme.horizontalPageMargin
                spacing: Theme.paddingMedium
                visible: page.call.inCall === true && page.jobsText().length > 0

                Rectangle {
                    width: Theme.paddingMedium
                    height: width
                    radius: width / 2
                    color: "#d24b4e"
                    anchors.verticalCenter: parent.verticalCenter
                }
                Label {
                    text: page.jobsText()
                    color: Theme.highlightColor
                    font.pixelSize: Theme.fontSizeSmall
                }
            }

            // Where the web view shows the video.
            Rectangle {
                id: inlineVideo

                width: parent.width
                height: visible ? Math.round(width * 9 / 16) : 0
                visible: page.hasVideo && !page.fullVideo
                color: "black"
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryHighlightColor
                text: page.videoText() + " · " + qsTr("Turn the phone to see it bigger, pinch to zoom")
                visible: inlineVideo.visible
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: page.call.facing === "environment" ? qsTr("Use the front camera")
                                                         : qsTr("Use the back camera")
                visible: page.call.camera === "on"
                onClicked: calls.switchCamera()
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                color: Theme.highlightColor
                text: page.call.problem || page.call.cameraProblem || ""
                visible: text.length > 0
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryHighlightColor
                text: page.call.notice || ""
                visible: text.length > 0
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                color: Theme.secondaryHighlightColor
                text: page.call.speakingText || " "
            }

            Flow {
                id: flow

                // Two, three or four in a row, as wide as the screen allows.
                readonly property int perRow: Math.max(2, Math.min(4, Math.floor(width / (Theme.itemSizeHuge * 1.2))))

                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                spacing: Theme.paddingMedium

                Repeater {
                    model: page.people

                    BackgroundItem {
                        width: (flow.width - (flow.perRow - 1) * flow.spacing) / flow.perRow
                        height: person.height + Theme.paddingSmall
                        enabled: page.call.isHost === true && !modelData.self
                        highlighted: down || page.chosenSession === modelData.session
                        onClicked: page.chosenSession = page.chosenSession === modelData.session
                                                        ? "" : modelData.session

                        CallPerson {
                            id: person

                            width: parent.width
                            name: modelData.name
                            avatarUrl: modelData.avatarUrl
                            speaking: modelData.speaking
                            muted: modelData.muted
                            hand: modelData.hand
                            host: modelData.host
                            hostText: qsTr("Host")
                            reaction: page.reactionOf(modelData.user)
                            pictureSize: Math.min(Theme.itemSizeHuge, width - 2 * Theme.paddingMedium)
                        }
                    }
                }
            }

            // The host's actions on the tapped person.
            Column {
                width: parent.width
                spacing: Theme.paddingSmall
                visible: page.chosen !== null && page.call.isHost === true

                SectionHeader {
                    text: page.chosen ? page.chosen.name : ""
                }
                Flow {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * x
                    spacing: Theme.paddingMedium

                    Button {
                        text: qsTr("Mute")
                        visible: page.chosen !== null && !page.chosen.muted
                        onClicked: calls.hostAction(page.call.channelId, "mute", page.chosenSession, "")
                    }
                    Button {
                        text: qsTr("Lower hand")
                        visible: page.chosen !== null && page.chosen.hand
                        onClicked: calls.hostAction(page.call.channelId, "lower-hand", page.chosenSession, "")
                    }
                    Button {
                        text: qsTr("Stop screen share")
                        visible: page.chosen !== null && page.chosen.screen === true
                        onClicked: calls.hostAction(page.call.channelId, "screen-off", page.chosenSession, "")
                    }
                    Button {
                        text: qsTr("Make host")
                        onClicked: {
                            calls.hostAction(page.call.channelId, "make", "", page.chosen.user)
                            page.chosenSession = ""
                        }
                    }
                    Button {
                        text: qsTr("Remove")
                        onClicked: {
                            var session = page.chosenSession
                            remorse.execute(qsTr("Removing from the call"), function() {
                                calls.hostAction(page.call.channelId, "remove", session, "")
                            })
                            page.chosenSession = ""
                        }
                    }
                }
            }

            // Reactions of the last 10 seconds.
            Flow {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                spacing: Theme.paddingMedium
                visible: (page.call.reactions || []).length > 0

                Repeater {
                    model: page.call.reactions || []

                    Label {
                        text: modelData.literal + " " + modelData.name
                        font.pixelSize: Theme.fontSizeExtraSmall
                        color: Theme.secondaryHighlightColor
                    }
                }
            }

            // Live captions.
            Column {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                spacing: Theme.paddingSmall
                visible: (page.call.captions || []).length > 0

                Repeater {
                    model: page.call.captions || []

                    Label {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: modelData.name + ": " + modelData.text
                        font.pixelSize: Theme.fontSizeSmall
                        color: Theme.primaryColor
                    }
                }
            }

            BusyIndicator {
                anchors.horizontalCenter: parent.horizontalCenter
                size: BusyIndicatorSize.Medium
                running: page.call.active === true && page.call.inCall !== true
                visible: running
            }

            // Gecko held back the sound and the autoplay setting did not
            // help: a tap on a button does.
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Start the sound")
                visible: page.call.inCall === true && page.call.canPlayAudio === false
                onClicked: calls.startAudio()
            }
        }

        Row {
            id: buttons

            anchors {
                horizontalCenter: parent.horizontalCenter
                top: column.bottom
                topMargin: Theme.paddingLarge * 2
            }
            spacing: page.call.canCamera === true ? Theme.paddingMedium : Theme.paddingLarge
            visible: page.call.active === true

            Column {
                spacing: Theme.paddingSmall

                IconButton {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: Theme.itemSizeLarge
                    height: width
                    enabled: page.call.inCall === true
                    icon.source: page.call.muted ? "image://theme/icon-m-mic-mute"
                                                 : "image://theme/icon-m-mic"
                    onClicked: calls.setMuted(!page.call.muted)
                }
                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: page.call.muted ? qsTr("Unmute") : qsTr("Mute")
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: Theme.secondaryColor
                }
            }

            Column {
                spacing: Theme.paddingSmall
                visible: page.call.canCamera === true

                IconButton {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: Theme.itemSizeLarge
                    height: width
                    enabled: page.call.inCall === true && page.call.camera !== "starting"
                    highlighted: down || page.call.camera === "on"
                    icon.source: "image://theme/icon-m-video"
                    onClicked: calls.setCamera(page.call.camera !== "on")
                }
                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: page.call.camera === "on" ? qsTr("Camera off") : qsTr("Camera")
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: Theme.secondaryColor
                }
            }

            Column {
                spacing: Theme.paddingSmall

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: Theme.itemSizeLarge
                    height: width
                    radius: width / 2
                    color: page.call.handUp ? "#ffbc1f" : Theme.rgba(Theme.highlightBackgroundColor, 0.3)
                    opacity: page.call.inCall === true ? 1 : 0.4

                    Label {
                        anchors.centerIn: parent
                        text: "\u270B"
                        font.pixelSize: Theme.fontSizeLarge
                    }

                    MouseArea {
                        anchors.fill: parent
                        enabled: page.call.inCall === true
                        onClicked: calls.raiseHand(!page.call.handUp)
                    }
                }
                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: page.call.handUp ? qsTr("Lower hand") : qsTr("Hand up")
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: Theme.secondaryColor
                }
            }

            Column {
                spacing: Theme.paddingSmall

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: Theme.itemSizeLarge
                    height: width
                    radius: width / 2
                    color: page.picking ? Theme.rgba(Theme.highlightColor, 0.5) : Theme.rgba(Theme.highlightBackgroundColor, 0.3)
                    opacity: page.call.inCall === true ? 1 : 0.4

                    Label {
                        anchors.centerIn: parent
                        text: "\ud83d\ude42"
                        font.pixelSize: Theme.fontSizeLarge
                    }

                    MouseArea {
                        anchors.fill: parent
                        enabled: page.call.inCall === true
                        onClicked: page.picking = !page.picking
                    }
                }
                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: qsTr("React")
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: Theme.secondaryColor
                }
            }

            Column {
                spacing: Theme.paddingSmall

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: Theme.itemSizeLarge
                    height: width
                    radius: width / 2
                    color: leaveArea.pressed ? "#a83032" : "#d24b4e"

                    Image {
                        anchors.centerIn: parent
                        source: "image://theme/icon-m-call?#ffffff"
                        rotation: 135
                    }

                    MouseArea {
                        id: leaveArea

                        anchors.fill: parent
                        onClicked: {
                            calls.leave()
                            pageStack.pop()
                        }
                    }
                }
                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: qsTr("Leave")
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: Theme.secondaryColor
                }
            }
        }

        // The quick reactions.
        Row {
            id: picker

            anchors {
                horizontalCenter: parent.horizontalCenter
                top: buttons.bottom
                topMargin: Theme.paddingLarge
            }
            spacing: Theme.paddingMedium
            visible: page.picking && page.call.inCall === true
            height: visible ? implicitHeight : 0

            Repeater {
                model: page.quickReactions

                BackgroundItem {
                    width: Theme.itemSizeMedium
                    height: width
                    onClicked: {
                        calls.sendReaction(modelData[0], modelData[1], modelData[2])
                        page.picking = false
                    }

                    Label {
                        anchors.centerIn: parent
                        text: modelData[2]
                        font.pixelSize: Theme.fontSizeExtraLarge
                    }
                }
            }
        }

        Button {
            anchors {
                horizontalCenter: parent.horizontalCenter
                top: column.bottom
                topMargin: Theme.paddingLarge * 2
            }
            text: qsTr("Close")
            visible: page.call.active !== true
            onClicked: pageStack.pop()
        }
    }

    // The phone turned: the video over the whole page (CallEngine's web
    // view lies on top of it).
    Rectangle {
        id: fullVideoArea

        anchors.fill: parent
        color: "black"
        visible: page.fullVideo
    }

    RemorsePopup {
        id: remorse
    }

    // At the ear: black, no taps.
    ProximitySensor {
        id: proximity

        // On also while the screen is off, so it never keeps an old "near".
        alwaysOn: true
        active: page.status === PageStatus.Active && page.call.inCall === true
                && Qt.application.active
        onActiveChanged: page.sensorNear = false
        onReadingChanged: page.sensorNear = reading !== null && reading.near === true
    }

    Timer {
        id: wakeTimer

        interval: 15 * 1000
        onTriggered: page.woken = false
    }

    DisplayBlanking {
        preventBlanking: page.near
    }

    Rectangle {
        anchors.fill: parent
        color: "black"
        visible: page.near
        z: 100

        Label {
            anchors.centerIn: parent
            width: parent.width - 2 * Theme.horizontalPageMargin
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: qsTr("Hold a finger here to show the call")
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.rgba(Theme.secondaryColor, 0.35)
        }

        MouseArea {
            anchors.fill: parent
            onPressAndHold: {
                page.woken = true
                wakeTimer.restart()
            }
        }
    }
}
