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

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + buttons.height + 2 * Theme.paddingLarge

        PullDownMenu {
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

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                color: Theme.highlightColor
                text: page.call.problem || ""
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

                    CallPerson {
                        width: (flow.width - (flow.perRow - 1) * flow.spacing) / flow.perRow
                        name: modelData.name
                        avatarUrl: modelData.avatarUrl
                        speaking: modelData.speaking
                        muted: modelData.muted
                        pictureSize: Math.min(Theme.itemSizeHuge, width - 2 * Theme.paddingMedium)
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
            spacing: Theme.paddingLarge * 2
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
