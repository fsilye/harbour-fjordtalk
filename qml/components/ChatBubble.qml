// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    ChatBubble - a rounded bubble around one chat message: optionally the
    author's name on top, the message (StyledText) and the time at the
    bottom right. It is as wide as its text, up to maxWidth. Own messages
    use the ambience's highlight color, others a faint primary color, so
    it fits both dark and light ambiences.

    Properties:
        author (string)    - shown on top when showAuthor is true.
        showAuthor (bool)  - show the author (first message of a group).
        html (string)      - the message as Qt StyledText.
        files (var)        - attached files (PostAttachment), shown above the text.
        timeText (string)  - e.g. "08:31".
        own (bool)         - written by the user: highlight color.
        maxWidth (real)    - the widest the bubble may get.

    Signals:
        linkActivated(string link)

    Example:
        ChatBubble {
            html: "Hello <b>world</b>"
            timeText: "08:31"
            maxWidth: parent.width * 0.75
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Rectangle {
    id: root

    property string author
    property bool showAuthor
    property string html
    property var files: []
    property string timeText
    property bool own
    property real maxWidth: Theme.itemSizeHuge * 3

    readonly property real padding: Theme.paddingMedium
    readonly property real textMaxWidth: maxWidth - 2 * padding

    signal linkActivated(string link)

    width: Math.max(message.visible ? message.width : 0, timeLabel.width, attachments.width,
                    authorLabel.visible ? authorLabel.width : 0) + 2 * padding
    height: content.height + 2 * padding
    radius: Theme.paddingLarge
    color: own ? Theme.rgba(Theme.highlightBackgroundColor, 0.35)
               : Theme.rgba(Theme.primaryColor, 0.1)

    Column {
        id: content

        x: root.padding
        y: root.padding
        width: root.width - 2 * root.padding

        Label {
            id: authorLabel

            width: Math.min(implicitWidth, root.textMaxWidth)
            text: root.author
            truncationMode: TruncationMode.Fade
            font.pixelSize: Theme.fontSizeSmall
            font.bold: true
            color: Theme.secondaryHighlightColor
            visible: root.showAuthor
        }

        Column {
            id: attachments

            spacing: Theme.paddingSmall

            Repeater {
                model: root.files

                PostAttachment {
                    file: modelData
                    maxWidth: root.textMaxWidth
                }
            }
        }

        Label {
            id: message

            width: Math.min(implicitWidth, root.textMaxWidth)
            text: root.html
            textFormat: Text.StyledText
            wrapMode: Text.Wrap
            linkColor: Theme.highlightColor
            color: Theme.primaryColor
            visible: text.length > 0
            onLinkActivated: root.linkActivated(link)
        }

        Label {
            id: timeLabel

            x: parent.width - width
            text: root.timeText
            font.pixelSize: Theme.fontSizeTiny
            color: Theme.secondaryColor
        }
    }
}
