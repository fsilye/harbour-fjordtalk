// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    SavedMessageDelegate - a list row for one message from many chats
    (saved messages, search results): who wrote it
    and in which chat, when, the first lines of the text and the names of
    its files. Emits ListItem's clicked() and pressAndHold() as usual; links
    in the text are not active, so a tap anywhere is a tap on the row.

    Properties:
        author (string)      - who wrote it.
        channelName (string) - the chat; left out when it is the author's.
        html (string)        - the message as Qt StyledText.
        fileNames (string)   - its files; may be empty.
        createdAt (date)     - when it was sent.

    Example:
        delegate: SavedMessageDelegate {
            author: model.author
            channelName: model.channelName
            html: model.html
            createdAt: model.createdAt
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

ListItem {
    id: root

    property string author
    property string channelName
    property string html
    property string fileNames
    property date createdAt

    contentHeight: column.height + 2 * Theme.paddingMedium

    Column {
        id: column

        x: Theme.horizontalPageMargin
        y: Theme.paddingMedium
        width: parent.width - 2 * x

        Label {
            width: parent.width
            text: root.channelName.length === 0 || root.channelName === root.author
                  ? root.author : root.author + " · " + root.channelName
            truncationMode: TruncationMode.Fade
            font.pixelSize: Theme.fontSizeSmall
            color: Theme.highlightColor
        }

        Label {
            width: parent.width
            text: root.html
            textFormat: Text.StyledText
            wrapMode: Text.Wrap
            maximumLineCount: 5
            elide: Text.ElideRight
            linkColor: color
            color: root.highlighted ? Theme.highlightColor : Theme.primaryColor
            visible: text.length > 0
        }

        Label {
            width: parent.width
            text: root.fileNames
            truncationMode: TruncationMode.Fade
            font.pixelSize: Theme.fontSizeExtraSmall
            font.italic: true
            color: root.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
            visible: text.length > 0
        }

        Label {
            width: parent.width
            text: Qt.formatDateTime(root.createdAt, Qt.DefaultLocaleShortDate)
            truncationMode: TruncationMode.Fade
            font.pixelSize: Theme.fontSizeExtraSmall
            color: root.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
        }
    }
}
