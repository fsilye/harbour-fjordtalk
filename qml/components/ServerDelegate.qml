// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    ServerDelegate - a list row for one Mattermost server: the server icon
    (LineIcon), the name, and the username and address. The current server
    ("active") is marked with a highlight strip, an accent bar on the left
    and highlight-colored name and icon. Emits ListItem's clicked() and
    supports ListItem's menu as usual.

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
import "." // the FontScale singleton needs an explicit import

ListItem {
    id: root

    property string displayName
    property string server
    property string username
    property bool active

    contentHeight: Math.max(Theme.itemSizeMedium, texts.height + 2 * Theme.paddingMedium)

    Rectangle {
        anchors.fill: parent
        color: Theme.rgba(Theme.highlightBackgroundColor, 0.15)
        visible: root.active

        Rectangle {
            width: Theme.paddingSmall
            height: parent.height
            color: Theme.highlightColor
        }
    }

    LineIcon {
        id: icon

        name: "server"
        size: Theme.iconSizeMedium * FontScale.factor
        highlighted: root.highlighted || root.active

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
