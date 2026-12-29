// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    CallCard - a Mattermost Calls post in a chat (mockups K1 and K4 of
    2026-12-29): a phone in a round tile, green while the call goes on,
    then a title ("Kari started a call", "Call ended") and a line below it
    ("12:40 · 2 in the call", "23 min · kari and you"). Grows with the
    system text size.

    Properties:
        title (string)    - the first line.
        subtitle (string) - the second line; hidden when empty.
        active (bool)     - the call goes on: the phone is green.
        maxWidth (real)   - the widest the card may get.

    Example:
        CallCard {
            title: "Kari started a call"
            subtitle: "12:40 · 2 in the call"
            active: true
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0
import "." // the FontScale singleton needs an explicit import

Item {
    id: root

    property string title
    property string subtitle
    property bool active
    property real maxWidth: Theme.itemSizeHuge * 3

    // Mattermost's green for a call going on, as in the mockups.
    readonly property color callColor: "#5fd38a"
    readonly property real tileSize: Theme.iconSizeMedium * Math.min(FontScale.factor, 1.5)

    width: Math.min(maxWidth, tile.width + Theme.paddingMedium
                              + Math.max(titleLabel.implicitWidth, subtitleLabel.implicitWidth))
    height: Math.max(tile.height, texts.height)

    Rectangle {
        id: tile

        width: root.tileSize
        height: width
        radius: width / 2
        color: Theme.rgba(Theme.primaryColor, 0.1)
        anchors.verticalCenter: parent.verticalCenter

        LineIcon {
            anchors.centerIn: parent
            name: "phone"
            size: root.tileSize * 0.5
            color: root.active ? root.callColor : Theme.primaryColor
        }
    }

    Column {
        id: texts

        anchors {
            left: tile.right
            leftMargin: Theme.paddingMedium
            right: parent.right
            verticalCenter: parent.verticalCenter
        }

        Label {
            id: titleLabel

            width: parent.width
            text: root.title
            wrapMode: Text.Wrap
            color: Theme.primaryColor
        }

        Label {
            id: subtitleLabel

            width: parent.width
            text: root.subtitle
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.secondaryColor
            visible: text.length > 0
        }
    }
}
