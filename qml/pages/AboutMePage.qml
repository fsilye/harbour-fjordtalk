// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// About me: the logged-in user on the active server (myProfile): profile
// picture, username, name, nickname, position, e-mail - what the server
// shows - and the status. Picking a status (Online, Away, Do Not Disturb,
// Offline) saves it on the server at once, so it applies on every device
// the user is logged in on; while the page is open the status is fetched
// again every few seconds, so a change made elsewhere shows up too.
// Then the custom status (customStatus): the one set now, and the presets
// In office, Home Office, Out sick and Vacation, each with its emoji. Last
// the two places for the location-based custom status (geoFence; turned
// on in Settings): the work place and home, pinned at the current position
// or picked in Organic Maps - the user copies the place there and comes
// back, and the copied coordinates or share link are used.
// Opened from the pulley menus of Teams and of the chat list.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    readonly property var details: myProfile.details
    readonly property var statuses: ["online", "away", "dnd", "offline"]
    // Organic Maps was opened to pick this place ("office", "home").
    property string mapsKind
    property string notice // positioning problems

    function whereText(place) {
        switch (place) {
        case "office": return qsTr("Last check: at your work place")
        case "home": return qsTr("Last check: at home")
        case "elsewhere": return qsTr("Last check: elsewhere")
        default: return ""
        }
    }

    function pickInMaps(kind) {
        notice = ""
        mapsKind = kind
        if (!geoFence.openMaps()) {
            mapsKind = ""
            notice = qsTr("Could not open Organic Maps.")
        }
    }

    // Back from Organic Maps: use the place the user copied there.
    function takeCopiedPlace() {
        var kind = mapsKind
        mapsKind = ""
        if (geoFence.usePlaceText(kind, Clipboard.text))
            Notices.show(qsTr("Place saved"), Notice.Short)
        else
            notice = qsTr("No place was copied in Organic Maps. Copy its coordinates or share link, then try again.")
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

    Connections {
        target: Qt.application
        onActiveChanged: {
            if (Qt.application.active && page.mapsKind.length > 0)
                page.takeCopiedPlace()
        }
    }

    Connections {
        target: geoFence
        onFailed: page.notice = message
        onLocatingChanged: {
            if (geoFence.locating)
                page.notice = ""
        }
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

            SectionHeader {
                text: qsTr("Custom status")
            }

            // The custom status now, and the presets to choose from.
            Row {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                spacing: Theme.paddingMedium

                Image {
                    width: Theme.iconSizeSmallPlus
                    height: width
                    anchors.verticalCenter: parent.verticalCenter
                    sourceSize.width: width
                    sourceSize.height: height
                    source: customStatus.imageUrl
                    visible: customStatus.emoji.length > 0
                }

                Label {
                    width: parent.width - (customStatus.emoji.length > 0
                                           ? Theme.iconSizeSmallPlus + parent.spacing : 0)
                    anchors.verticalCenter: parent.verticalCenter
                    text: customStatus.text.length > 0 ? customStatus.text
                                                       : qsTr("No custom status")
                    wrapMode: Text.Wrap
                    color: customStatus.text.length > 0 ? Theme.highlightColor
                                                        : Theme.secondaryHighlightColor
                }
            }

            Column {
                width: parent.width

                Repeater {
                    model: customStatus.presets

                    BackgroundItem {
                        readonly property bool chosen: customStatus.presetKey === modelData.key

                        width: parent.width
                        highlighted: down || chosen
                        onClicked: customStatus.setPreset(modelData.key)

                        Image {
                            id: presetIcon

                            x: Theme.horizontalPageMargin
                            width: Theme.iconSizeSmallPlus
                            height: width
                            anchors.verticalCenter: parent.verticalCenter
                            sourceSize.width: width
                            sourceSize.height: height
                            source: modelData.imageUrl
                        }

                        Label {
                            anchors {
                                left: presetIcon.right
                                leftMargin: Theme.paddingMedium
                                right: parent.right
                                rightMargin: Theme.horizontalPageMargin
                                verticalCenter: parent.verticalCenter
                            }
                            text: modelData.text
                            truncationMode: TruncationMode.Fade
                            color: parent.highlighted ? Theme.highlightColor : Theme.primaryColor
                        }
                    }
                }

                BackgroundItem {
                    width: parent.width
                    visible: customStatus.text.length > 0 || customStatus.emoji.length > 0
                    onClicked: customStatus.clear()

                    Label {
                        x: Theme.horizontalPageMargin + Theme.iconSizeSmallPlus + Theme.paddingMedium
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("Clear custom status")
                        color: parent.highlighted ? Theme.highlightColor : Theme.secondaryColor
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

            SectionHeader {
                text: qsTr("Places for the custom status")
            }

            ParagraphLabel {
                text: settings.geoStatus
                      ? qsTr("Every 5 minutes FjordTalk checks where the phone is. Within 100 metres of your work place your custom status becomes In office, near your home Home Office. A custom status you chose yourself is never replaced.")
                      : qsTr("Turn on Custom status by location in Settings to have In office and Home Office set by where the phone is.")
                color: Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeSmall
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: page.whereText(geoFence.lastPlace)
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.highlightColor
                visible: settings.geoStatus && text.length > 0
            }

            PlaceSetter {
                width: parent.width
                title: qsTr("Work place")
                iconSource: emojiModel.imageFor("office")
                placeText: geoFence.officeText
                locating: geoFence.locating
                mapsAvailable: geoFence.mapsAvailable
                onHereRequested: geoFence.useCurrentPosition("office")
                onMapsRequested: page.pickInMaps("office")
                onClearRequested: geoFence.clearPlace("office")
            }

            PlaceSetter {
                width: parent.width
                title: qsTr("Home")
                iconSource: emojiModel.imageFor("house_with_garden")
                placeText: geoFence.homeText
                locating: geoFence.locating
                mapsAvailable: geoFence.mapsAvailable
                onHereRequested: geoFence.useCurrentPosition("home")
                onMapsRequested: page.pickInMaps("home")
                onClearRequested: geoFence.clearPlace("home")
            }

            ParagraphLabel {
                text: qsTr("In Organic Maps, find the place, open it and copy its coordinates or share link (Share → Copy). Then come back to FjordTalk: the copied place is used.")
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryColor
                visible: geoFence.mapsAvailable
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: page.notice.length > 0 ? page.notice
                      : customStatus.errorText.length > 0 ? customStatus.errorText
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
    }
}
