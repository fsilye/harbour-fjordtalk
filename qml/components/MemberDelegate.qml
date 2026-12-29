// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    MemberDelegate - a list row for one member of a channel: the profile
    picture (a person icon when there is none), the username and, below
    it, the full name. Grows with the system text size.

    Properties:
        username (string)   - shown as "@username".
        fullName (string)   - second line; hidden when empty.
        avatarUrl (url)     - the profile picture; empty for none.
        status (string)     - their status as a StatusDot on the picture:
                              "online", "away", "dnd", "offline" or empty.
        chosen (bool)       - highlighted, with a check mark on the right, for
                              choosing people.
        emojiUrl (url)      - an emoji picture on the right (who reacted with
                              what); empty for none.

    Example:
        delegate: MemberDelegate {
            username: model.username
            fullName: model.fullName
            avatarUrl: model.avatarUrl
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0
import "." // the FontScale singleton needs an explicit import

ListItem {
    id: root

    property string username
    property string fullName
    property string avatarUrl
    property string status
    property bool chosen
    property string emojiUrl

    readonly property real pictureSize: Theme.iconSizeMedium * Math.min(FontScale.factor, 1.5)

    highlighted: down || chosen
    contentHeight: Math.max(Theme.itemSizeMedium, column.height + 2 * Theme.paddingSmall)

    Item {
        id: picture

        x: Theme.horizontalPageMargin
        width: root.pictureSize
        height: width
        anchors.verticalCenter: parent.verticalCenter

        Avatar {
            id: avatar

            anchors.centerIn: parent
            source: root.avatarUrl
            size: root.pictureSize
        }

        Image {
            anchors.centerIn: parent
            source: "image://theme/icon-m-person"
            visible: !avatar.ready
        }
    }

    StatusDot {
        target: picture
        status: root.status
    }

    Column {
        id: column

        anchors {
            left: picture.right
            leftMargin: Theme.paddingMedium
            right: check.visible ? check.left : emoji.visible ? emoji.left : parent.right
            rightMargin: check.visible || emoji.visible ? Theme.paddingMedium
                                                        : Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }

        Label {
            width: parent.width
            text: "@" + root.username
            truncationMode: TruncationMode.Fade
            color: root.highlighted ? Theme.highlightColor : Theme.primaryColor
        }

        Label {
            width: parent.width
            text: root.fullName
            truncationMode: TruncationMode.Fade
            font.pixelSize: Theme.fontSizeExtraSmall
            color: root.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
            visible: text.length > 0
        }
    }

    Image {
        id: check

        anchors {
            right: parent.right
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
        source: "image://theme/icon-m-acknowledge?" + Theme.highlightColor
        visible: root.chosen
    }

    Image {
        id: emoji

        anchors {
            right: parent.right
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
        width: Theme.iconSizeSmallPlus
        height: width
        sourceSize.width: width
        sourceSize.height: height
        source: root.emojiUrl
        asynchronous: true
        visible: root.emojiUrl.length > 0 && !root.chosen
    }
}
