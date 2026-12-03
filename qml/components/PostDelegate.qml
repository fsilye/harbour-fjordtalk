// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    PostDelegate - one chat message: the author (with their profile picture
    when they have uploaded one), the time it was sent and
    the message text (StyledText, links open in the web browser). The
    user's own messages have the author in the highlight color; system
    messages ("joined the channel") are shown in italics.

    Properties:
        author (string)     - username of the writer.
        avatarUrl (url)     - the writer's profile picture; empty for none.
        html (string)       - the message as Qt StyledText.
        createdAt (date)    - when it was sent.
        own (bool)          - written by the logged-in user.
        system (bool)       - a system message.

    Example:
        delegate: PostDelegate {
            author: model.author
            avatarUrl: model.avatarUrl
            html: model.html
            createdAt: model.createdAt
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

ListItem {
    id: root

    property string author
    property string avatarUrl
    property string html
    property var createdAt
    property bool own
    property bool system

    contentHeight: column.height + 2 * Theme.paddingSmall

    Column {
        id: column

        x: Theme.horizontalPageMargin
        y: Theme.paddingSmall
        width: parent.width - 2 * Theme.horizontalPageMargin

        Item {
            width: parent.width
            height: Math.max(avatar.height, authorLabel.height, timeLabel.height)

            Avatar {
                id: avatar

                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                source: root.avatarUrl
                size: Theme.iconSizeSmall * FontScale.factor
            }

            Label {
                id: authorLabel

                anchors.left: avatar.right
                anchors.leftMargin: avatar.ready ? Theme.paddingSmall : 0
                anchors.verticalCenter: parent.verticalCenter
                anchors.right: timeLabel.left
                anchors.rightMargin: Theme.paddingMedium
                text: root.author
                truncationMode: TruncationMode.Fade
                font.pixelSize: Theme.fontSizeSmall
                font.bold: true
                color: root.own ? Theme.highlightColor : Theme.secondaryHighlightColor
            }

            Label {
                id: timeLabel

                anchors.right: parent.right
                anchors.baseline: authorLabel.baseline
                text: Qt.formatDateTime(root.createdAt, Qt.DefaultLocaleShortDate)
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryColor
            }
        }

        Label {
            width: parent.width
            text: root.html
            textFormat: Text.StyledText
            wrapMode: Text.Wrap
            linkColor: Theme.highlightColor
            font.italic: root.system
            color: root.system ? Theme.secondaryColor : Theme.primaryColor
            onLinkActivated: Qt.openUrlExternally(link)
        }
    }
}
