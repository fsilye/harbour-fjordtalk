// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    ServerDelegate - a list row for one Mattermost server: an icon with the
    initials of its name, the name, the address and the username. The
    current server ("active") has its name in the highlight color. Emits
    ListItem's clicked() and supports ListItem's menu as usual.

    Properties:
        displayName (string) - the server's site name.
        server (string)      - the server address.
        username (string)    - the user's name on it; optional.
        active (bool)        - the server in use.

    Example:
        delegate: ServerDelegate {
            displayName: model.displayName
            server: model.server
            username: model.username
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

ListItem {
    id: root

    property string displayName
    property string server
    property string username
    property bool active

    contentHeight: Math.max(Theme.itemSizeMedium, texts.height + 2 * Theme.paddingMedium)

    TeamIcon {
        id: icon

        size: Theme.iconSizeMedium * FontScale.factor
        displayName: root.displayName

        anchors {
            left: parent.left
            leftMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
    }

    Column {
        id: texts

        anchors {
            left: icon.right
            leftMargin: Theme.paddingLarge
            right: parent.right
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }

        Label {
            width: parent.width
            text: root.displayName
            truncationMode: TruncationMode.Fade
            color: root.highlighted || root.active ? Theme.highlightColor : Theme.primaryColor
        }

        Label {
            width: parent.width
            text: root.username.length > 0 ? "@" + root.username + " · " + root.server
                                           : root.server
            truncationMode: TruncationMode.Fade
            font.pixelSize: Theme.fontSizeExtraSmall
            color: root.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
        }
    }
}
