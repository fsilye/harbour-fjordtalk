// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    CallPerson - someone in a call, as a tile on the call page (mockup K2 of
    2026-12-29): the round profile picture, or the initials while there is
    none, a green ring while they speak, a crossed-out microphone while they
    are muted, and the name below. Grows with the system text size.

    Properties:
        name (string)      - the name shown below the picture.
        avatarUrl (url)    - the profile picture; empty for none.
        speaking (bool)    - they speak now.
        muted (bool)       - their microphone is off.
        pictureSize (real) - the picture's width and height.

    Example:
        CallPerson {
            width: Theme.itemSizeHuge
            name: "kari"
            speaking: true
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Item {
    id: root

    property string name
    property string avatarUrl
    property bool speaking
    property bool muted
    property real pictureSize: Theme.itemSizeLarge

    // Mattermost's green for a call, as in the mockups.
    readonly property color callColor: "#5fd38a"

    height: column.height

    Column {
        id: column

        width: parent.width
        spacing: Theme.paddingSmall

        Item {
            width: root.pictureSize + 2 * Theme.paddingSmall
            height: width
            anchors.horizontalCenter: parent.horizontalCenter

            // The ring while speaking.
            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: "transparent"
                border.width: Theme.paddingSmall / 2 + 1
                border.color: root.callColor
                visible: root.speaking
            }

            Rectangle {
                anchors.centerIn: parent
                width: root.pictureSize
                height: width
                radius: width / 2
                color: Theme.rgba(Theme.highlightBackgroundColor, 0.3)
                visible: !avatar.ready

                Label {
                    anchors.centerIn: parent
                    text: root.name.substring(0, 2).toUpperCase()
                    color: Theme.highlightColor
                    font.pixelSize: Theme.fontSizeLarge
                }
            }

            Avatar {
                id: avatar

                anchors.centerIn: parent
                source: root.avatarUrl
                size: root.pictureSize
            }

            Rectangle {
                anchors {
                    right: parent.right
                    bottom: parent.bottom
                }
                width: Theme.iconSizeSmall + Theme.paddingSmall
                height: width
                radius: width / 2
                color: Theme.highlightDimmerColor
                visible: root.muted

                Image {
                    anchors.centerIn: parent
                    width: Theme.iconSizeSmall
                    height: width
                    sourceSize.width: width
                    sourceSize.height: height
                    source: "image://theme/icon-m-mic-mute?" + Theme.primaryColor
                }
            }
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: root.name
            truncationMode: TruncationMode.Fade
            font.pixelSize: Theme.fontSizeSmall
            color: root.speaking ? Theme.highlightColor : Theme.primaryColor
        }
    }
}
