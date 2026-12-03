// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    ChannelDelegate - a list row for one channel or direct message: an icon
    for the kind of channel (or, for a direct message, the other user's
    profile picture when they have uploaded one) and its name. Emits
    ListItem's clicked() as usual. The icon and row height grow with the
    system text size.

    Properties:
        displayName (string) - the channel's name, or the other user's name.
        avatarUrl (url)      - profile picture shown instead of the icon;
                               empty for none.
        type (string)        - Mattermost channel type: "O" public, "P" private,
                               "D" direct message, "G" group message.

    Example:
        delegate: ChannelDelegate {
            displayName: model.displayName
            type: model.type
            avatarUrl: model.avatarUrl
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

ListItem {
    id: root

    property string displayName
    property string type
    property string avatarUrl

    readonly property var icons: ({
        "O": "image://theme/icon-m-chat",
        "P": "image://theme/icon-m-device-lock",
        "D": "image://theme/icon-m-person",
        "G": "image://theme/icon-m-users"
    })

    contentHeight: Math.max(Theme.itemSizeSmall, label.height + 2 * Theme.paddingMedium)

    HighlightImage {
        id: icon

        width: Theme.iconSizeMedium * FontScale.factor
        height: width
        sourceSize.width: width
        sourceSize.height: height
        source: root.icons[root.type] || root.icons["O"]
        highlighted: root.highlighted
        visible: !avatar.ready

        anchors {
            left: parent.left
            leftMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
    }

    Avatar {
        id: avatar

        anchors.centerIn: icon
        source: root.avatarUrl
        size: icon.width
    }

    Label {
        id: label

        text: root.displayName
        truncationMode: TruncationMode.Fade
        color: root.highlighted ? Theme.highlightColor : Theme.primaryColor

        anchors {
            left: icon.right
            leftMargin: Theme.paddingLarge
            right: parent.right
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
    }
}
