// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// About me: the logged-in user on the active server (myProfile): profile
// picture, username, name, nickname, position, e-mail - what the server
// shows - and the status. Picking a status (Online, Away, Do Not Disturb,
// Offline) saves it on the server at once, so it applies on every device
// the user is logged in on; while the page is open the status is fetched
// again every few seconds, so a change made elsewhere shows up too.
// Opened from the pulley menu of the chat list (ChannelsPage).
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    readonly property var details: myProfile.details
    readonly property var statuses: ["online", "away", "dnd", "offline"]

    function statusColor(status) {
        switch (status) {
        case "online": return "#3db887"
        case "away": return "#ffbc1f"
        case "dnd": return "#d24b4e"
        default: return Theme.secondaryColor
        }
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: myProfile.load()

    Timer {
        interval: 15000
        repeat: true
        running: page.status === PageStatus.Active && Qt.application.active
        onTriggered: myProfile.refreshStatus()
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        PullDownMenu {
            busy: myProfile.busy

            MenuItem {
                text: qsTr("Refresh")
                onClicked: myProfile.load()
            }
        }

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: qsTr("About me")
                description: session.accountSiteName
            }

            Item {
                width: avatar.width
                height: avatar.height
                anchors.horizontalCenter: parent.horizontalCenter

                Avatar {
                    id: avatar

                    source: page.details.avatarUrl || ""
                    size: Theme.itemSizeHuge * Math.min(FontScale.factor, 1.5)
                }

                // The status, as a dot on the picture's corner.
                Rectangle {
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    width: avatar.width / 4
                    height: width
                    radius: width / 2
                    color: page.statusColor(myProfile.status)
                    border.width: Math.max(2, width / 8)
                    border.color: Theme.highlightDimmerColor
                    visible: myProfile.status.length > 0
                }
            }

            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: page.details.fullName || page.details.username || ""
                truncationMode: TruncationMode.Fade
                color: Theme.highlightColor
                font.pixelSize: Theme.fontSizeLarge
            }

            ComboBox {
                id: statusBox

                width: parent.width
                label: qsTr("Status")
                currentIndex: page.statuses.indexOf(myProfile.status)
                enabled: myProfile.status.length > 0

                menu: ContextMenu {
                    MenuItem {
                        text: qsTr("Online")
                        onClicked: myProfile.setStatus("online")
                    }

                    MenuItem {
                        text: qsTr("Away")
                        onClicked: myProfile.setStatus("away")
                    }

                    MenuItem {
                        text: qsTr("Do Not Disturb")
                        onClicked: myProfile.setStatus("dnd")
                    }

                    MenuItem {
                        text: qsTr("Offline")
                        onClicked: myProfile.setStatus("offline")
                    }
                }
            }

            DetailItem {
                label: qsTr("Username")
                value: "@" + page.details.username
                visible: !!page.details.username
            }

            DetailItem {
                label: qsTr("Full name")
                value: page.details.fullName || ""
                visible: !!page.details.fullName
            }

            DetailItem {
                label: qsTr("Nickname")
                value: page.details.nickname || ""
                visible: !!page.details.nickname
            }

            DetailItem {
                label: qsTr("Position")
                value: page.details.position || ""
                visible: !!page.details.position
            }

            DetailItem {
                label: qsTr("Email")
                value: page.details.email || ""
                visible: !!page.details.email
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: myProfile.errorText
            }
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: myProfile.busy && !page.details.username
    }

    // The ComboBox sets its own currentIndex when an item is picked; keep it
    // following the saved status (also when the server refused).
    Connections {
        target: myProfile
        onStatusChanged: statusBox.currentIndex = page.statuses.indexOf(myProfile.status)
    }
}
