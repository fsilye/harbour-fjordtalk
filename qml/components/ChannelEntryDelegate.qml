// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    ChannelEntryDelegate - a list row for a channel the user may join: its
    name, below it its purpose (at most two lines, hidden when empty), and
    "Joined" on the right when the user is a member. Grows with the system
    text size.

    Properties:
        title (string)       - the channel's display name.
        description (string) - its purpose; may be empty.
        joined (bool)        - the user is a member already.

    Example:
        delegate: ChannelEntryDelegate {
            title: model.displayName
            description: model.purpose
            onClicked: console.log("join", model.channelId)
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

ListItem {
    id: root

    property string title
    property string description
    property bool joined

    contentHeight: Math.max(Theme.itemSizeMedium, column.height + 2 * Theme.paddingMedium)

    Column {
        id: column

        anchors {
            left: parent.left
            leftMargin: Theme.horizontalPageMargin
            right: joinedLabel.visible ? joinedLabel.left : parent.right
            rightMargin: joinedLabel.visible ? Theme.paddingMedium : Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }

        Label {
            width: parent.width
            text: root.title
            textFormat: Text.PlainText
            truncationMode: TruncationMode.Fade
            color: root.highlighted ? Theme.highlightColor : Theme.primaryColor
        }

        Label {
            width: parent.width
            text: root.description
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            font.pixelSize: Theme.fontSizeExtraSmall
            color: root.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
            visible: text.length > 0
        }
    }

    Label {
        id: joinedLabel

        anchors {
            right: parent.right
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
        text: qsTr("Joined")
        font.pixelSize: Theme.fontSizeExtraSmall
        color: Theme.secondaryHighlightColor
        visible: root.joined
    }
}
