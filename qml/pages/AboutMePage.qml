// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// About me: the logged-in user on the active server (myProfile): profile
// picture, username, name, nickname, position, e-mail - what the server
// shows - and the status. Picking a status (Online, Away, Do Not Disturb,
// Offline) saves it on the server at once, so it applies on every device
// the user is logged in on; while the page is open the status is fetched
// again every few seconds, so a change made elsewhere shows up too.
// Do Not Disturb has "Clear after" (Don't clear, 30 minutes, 1 hour,
// Tomorrow) below it; the server puts the status from before back then.
// Then the custom status (customStatus) as a drop-down: In office, Home
// Office, Out sick, Vacation, Custom... (own text and emoji,
// CustomStatusDialog) and Clear status; the emoji of the one set now is
// shown beside it. Its "Clear after" (Don't clear, 30 minutes, 1 hour,
// 4 hours, Today, This week) is used for the next one picked, and changes
// the one shown.
// Opened from the pulley menus of Teams and of the chat list.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    readonly property var details: myProfile.details
    readonly property var statuses: ["online", "away", "dnd", "offline"]
    readonly property var dndKeys: ["", "thirty_minutes", "one_hour", "tomorrow"]
    readonly property var customKeys: ["", "thirty_minutes", "one_hour", "four_hours",
                                       "today", "this_week"]

    // The menu row for the custom status now: a preset, the own text
    // (Custom), or none.
    function customStatusIndex() {
        var presets = customStatus.presets
        for (var i = 0; i < presets.length; ++i) {
            if (presets[i].key === customStatus.presetKey)
                return i
        }
        return ownCustomStatus() ? presets.length : -1
    }

    function ownCustomStatus() {
        return customStatus.presetKey.length === 0
               && (customStatus.text.length > 0 || customStatus.emoji.length > 0)
    }

    function askForCustomStatus() {
        var own = ownCustomStatus()
        pageStack.push(Qt.resolvedUrl("CustomStatusDialog.qml"),
                       { emojiName: own ? customStatus.emoji : "",
                         statusText: own ? customStatus.text : "",
                         duration: customClearAfter.picked })
        menuSync.restart()
    }

    function statusColor(status) {
        switch (status) {
        case "online": return "#3db887"
        case "away": return "#ffbc1f"
        case "dnd": return "#d24b4e"
        default: return Theme.secondaryColor
        }
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: {
        myProfile.load()
        customStatus.load()
    }

    Timer {
        interval: 15000
        repeat: true
        running: page.status === PageStatus.Active && Qt.application.active
        onTriggered: myProfile.refreshStatus()
    }

    // The menu shows what is set, not what was tapped (a refused change,
    // a cancelled Custom...).
    Timer {
        id: menuSync

        interval: 0
        onTriggered: {
            statusMenu.currentIndex = page.customStatusIndex()
            customClearAfter.sync()
        }
    }

    Connections {
        target: customStatus
        onChanged: menuSync.restart()
        onErrorTextChanged: menuSync.restart()
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        PullDownMenu {
            busy: myProfile.busy

            MenuItem {
                text: qsTr("Refresh")
                onClicked: {
                    myProfile.load()
                    customStatus.load()
                }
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

            ClearAfterBox {
                id: dndClearAfter

                keys: page.dndKeys
                key: myProfile.dndKey
                description: myProfile.dndUntil
                visible: myProfile.status === "dnd"
                onChosen: myProfile.setDnd(key)
            }

            SectionHeader {
                text: qsTr("Custom status")
            }

            // The custom status as a drop-down: the presets, Custom... (own
            // text and emoji) and Clear status. Its emoji is shown to the left.
            Row {
                width: parent.width

                Item {
                    width: Theme.horizontalPageMargin + Theme.iconSizeSmallPlus
                    height: statusMenu.height

                    Image {
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        width: Theme.iconSizeSmallPlus
                        height: width
                        sourceSize.width: width
                        sourceSize.height: height
                        source: customStatus.imageUrl
                        visible: customStatus.emoji.length > 0
                    }
                }

                ComboBox {
                    id: statusMenu

                    width: parent.width - Theme.horizontalPageMargin - Theme.iconSizeSmallPlus
                    label: qsTr("Custom status")
                    description: customStatus.text.length === 0 && customStatus.emoji.length === 0
                                 ? qsTr("No custom status") : ""
                    currentIndex: page.customStatusIndex()

                    menu: ContextMenu {
                        Repeater {
                            model: customStatus.presets

                            MenuItem {
                                id: presetItem

                                text: modelData.text
                                onClicked: customStatus.setPreset(modelData.key,
                                                                  customClearAfter.picked)

                                // The preset's emoji, just left of the centred text.
                                Image {
                                    x: Math.max(Theme.paddingSmall,
                                                (presetItem.width - (presetItem.contentWidth
                                                                     || presetItem.implicitWidth)) / 2
                                                - width - Theme.paddingMedium)
                                    width: Theme.iconSizeSmall
                                    height: width
                                    anchors.verticalCenter: parent.verticalCenter
                                    sourceSize.width: width
                                    sourceSize.height: height
                                    source: modelData.imageUrl
                                }
                            }
                        }

                        MenuItem {
                            text: page.ownCustomStatus() ? customStatus.text : qsTr("Custom...")
                            onClicked: page.askForCustomStatus()
                        }

                        MenuItem {
                            text: qsTr("Clear status")
                            onClicked: customStatus.clear()
                        }
                    }
                }
            }

            ClearAfterBox {
                id: customClearAfter

                keys: page.customKeys
                key: customStatus.duration
                description: customStatus.until
                onChosen: customStatus.setDuration(key)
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
                text: customStatus.errorText.length > 0 ? customStatus.errorText
                                                        : myProfile.errorText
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
        onErrorTextChanged: dndClearAfter.sync()
    }
}
