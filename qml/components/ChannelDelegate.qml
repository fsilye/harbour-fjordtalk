// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    ChannelDelegate - a list row for one channel or direct message: an icon
    for the kind of channel (or, for a direct message, the other user's
    profile picture when they have uploaded one), its name and - when there
    are unread messages - the name in bold and a CountBadge. Emits
    ListItem's clicked() as usual. The icon and row height grow with the
    system text size.

    Properties:
        displayName (string) - the channel's name, or the other user's name.
        avatarUrl (url)      - profile picture shown instead of the icon;
                               empty for none.
        subtitle (string)    - optional second line, e.g. server and team, or
                               an unsent message.
        unreadCount (int)    - unread messages; 0 for none.
        mentionCount (int)   - unread mentions of the user; highlights the badge.
        muted (bool)         - shown faintly.
        placeholder (bool)   - takes no room and shows nothing.
        type (string)        - Mattermost channel type: "O" public, "P" private,
                               "D" direct message, "G" group message.
        callActive (bool)    - a Mattermost call goes on: a green phone.
        status (string)      - a direct message's other user's status, as a
                               StatusDot on the picture or icon: "online",
                               "away", "dnd", "offline" or empty.

    Example:
        delegate: ChannelDelegate {
            displayName: model.displayName
            type: model.type
            avatarUrl: model.avatarUrl
            unreadCount: model.unreadCount
            mentionCount: model.mentionCount
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0
import "." // the FontScale singleton needs an explicit import

ListItem {
    id: root

    property string displayName
    property string type
    property string avatarUrl
    property string status
    property bool callActive
    property string subtitle
    property int unreadCount
    property int mentionCount
    property bool muted
    property bool placeholder

    readonly property var icons: ({
        "O": "image://theme/icon-m-chat",
        "P": "image://theme/icon-m-device-lock",
        "D": "image://theme/icon-m-person",
        "G": "image://theme/icon-m-users"
    })

    // A picture fills its square, the icons do not: smaller, they look alike.
    readonly property real pictureSize: icon.width * 0.8

    // The same for all rows, with air between two pictures.
    contentHeight: placeholder ? 0 : Math.max(Theme.itemSizeSmall,
                                              pictureSize + 2 * Theme.paddingMedium,
                                              texts.height + 2 * Theme.paddingMedium)
    visible: !placeholder
    opacity: muted ? Theme.opacityHigh * 0.8 : 1.0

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
        size: root.pictureSize
    }

    // Where the picture is, or would be: the dot sits on its corner.
    Item {
        id: pictureBox

        anchors.centerIn: icon
        width: root.pictureSize
        height: width
    }

    StatusDot {
        target: pictureBox
        status: root.status
    }

    Column {
        id: texts

        anchors {
            left: icon.right
            leftMargin: Theme.paddingLarge
            right: callIcon.visible ? callIcon.left : badge.left
            rightMargin: Theme.paddingMedium
            verticalCenter: parent.verticalCenter
        }

        Label {
            width: parent.width
            text: root.displayName
            truncationMode: TruncationMode.Fade
            font.bold: root.unreadCount > 0
            color: root.highlighted || root.unreadCount > 0 ? Theme.highlightColor
                                                            : Theme.primaryColor
        }

        Label {
            width: parent.width
            text: root.subtitle
            textFormat: Text.PlainText
            truncationMode: TruncationMode.Fade
            font.pixelSize: Theme.fontSizeExtraSmall
            color: root.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
            visible: text.length > 0
        }
    }

    // A call goes on: Mattermost's green, as in the mockups.
    LineIcon {
        id: callIcon

        name: "phone"
        size: Theme.iconSizeSmall * FontScale.factor
        color: "#5fd38a"
        highlightColor: "#5fd38a"
        visible: root.callActive

        anchors {
            right: badge.left
            rightMargin: badge.width > 0 ? Theme.paddingMedium : 0
            verticalCenter: parent.verticalCenter
        }
    }

    CountBadge {
        id: badge

        count: root.unreadCount
        emphasized: root.mentionCount > 0

        anchors {
            right: parent.right
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
    }
}
