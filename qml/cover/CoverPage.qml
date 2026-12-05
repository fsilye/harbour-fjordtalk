// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The cover: one page per server the user is logged in to, with its unread
// messages and mentions, live from SyncService, and a dot that shows
// whether the live connection is up. The arrow (cover action) turns to the
// next server.
import QtQuick 2.0
import Sailfish.Silica 1.0

CoverBackground {
    id: cover

    property int current: 0

    function next() {
        current = syncService.count > 0 ? (current + 1) % syncService.count : 0
    }

    Image {
        id: logo

        anchors.horizontalCenter: parent.horizontalCenter
        y: Theme.paddingLarge
        width: Theme.iconSizeMedium
        height: width
        source: "../images/logo.png"
        sourceSize.width: width
        sourceSize.height: height
        opacity: 0.8
    }

    Label {
        anchors.centerIn: parent
        width: parent.width - 2 * Theme.paddingLarge
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        text: qsTr("Not logged in")
        color: Theme.secondaryColor
        visible: syncService.count === 0
    }

    Repeater {
        model: syncService

        Column {
            anchors.top: logo.bottom
            anchors.topMargin: Theme.paddingMedium
            x: Theme.paddingLarge
            width: cover.width - 2 * Theme.paddingLarge
            spacing: Theme.paddingSmall
            visible: index === Math.min(cover.current, syncService.count - 1)

            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: Theme.paddingSmall

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: Theme.paddingMedium
                    height: width
                    radius: width / 2
                    color: model.connected ? Theme.highlightColor : Theme.secondaryColor
                    opacity: model.connected ? 1.0 : 0.5
                }

                Label {
                    width: Math.min(implicitWidth, cover.width - 3 * Theme.paddingLarge)
                    text: model.displayName
                    truncationMode: TruncationMode.Fade
                    font.pixelSize: Theme.fontSizeSmall
                    color: Theme.highlightColor
                }
            }

            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: model.unread
                font.pixelSize: Theme.fontSizeHuge
                color: model.unread > 0 ? Theme.primaryColor : Theme.secondaryColor
            }

            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("unread")
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryColor
            }

            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("@ %1 mentions").arg(model.mentions)
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.highlightColor
                visible: model.mentions > 0
            }

            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "%1 / %2".arg(index + 1).arg(syncService.count)
                font.pixelSize: Theme.fontSizeTiny
                color: Theme.secondaryColor
                visible: syncService.count > 1
            }
        }
    }

    CoverActionList {
        enabled: syncService.count > 1

        CoverAction {
            iconSource: "image://theme/icon-cover-next"
            onTriggered: cover.next()
        }
    }
}
