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
        call (var)         - a Calls post: { title, subtitle, active } as a
                             CallCard in place of the text; null for none.
        files (var)        - attached files (PostAttachment), shown above the text.
        messageAttachments (var) - from integrations (AttachmentCard), shown
                             below the text; the bubble is then as wide as
                             maxWidth.
        downloads (var)    - by file id, see PostAttachment's download.
        replyText (string) - "author: words" of the message this replies to;
                             shown on top, with an arrow.
        replyCount (int)   - how many replies it has; shown below the text.
        priority (string)  - "important" or "urgent": a PriorityLabel on top.
        reactions (var)    - [{ name, count, own, imageUrl }]: ReactionBadges
                             over the top right corner, the first on the right.
        timeText (string)  - e.g. "08:31" or "Edited · 08:31".
        own (bool)         - written by the user: highlight color.
        maxWidth (real)    - the widest the bubble may get.

    Signals:
        linkActivated(string link)
        fileClicked(var file)
        pictureClicked(var file) - a picture, to show it full size.
        pictureHeld()      - a picture, held: as a tap on the message.
        reactionClicked(string name)
        reactionHeld(string name) - a reaction held: to see who reacted.
        attachmentAction(var action) - a button or menu of an AttachmentCard.
        threadClicked()    - the line about the replies, or what it replies to.
        authorClicked()    - the author's name, to see their profile.

    reactionOverlap (real, read-only): how far the reactions stick out above
    the bubble; leave that much room above it.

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
    property var call: null
    property var files: []
    property var messageAttachments: []
    property var downloads: ({})
    property string replyText
    property int replyCount
    property string priority
    property var reactions: []
    property string timeText
    property bool own
    property real maxWidth: Theme.itemSizeHuge * 3

    readonly property real padding: Theme.paddingMedium
    readonly property real textMaxWidth: maxWidth - 2 * padding
    readonly property real reactionOverlap: reactionRow.visible ? reactionRow.height / 2 : 0

    signal linkActivated(string link)
    signal fileClicked(var file)
    signal pictureClicked(var file)
    signal pictureHeld()
    signal reactionClicked(string name)
    signal reactionHeld(string name)
    signal attachmentAction(var action)
    signal threadClicked()
    signal authorClicked()

    width: Math.max(message.visible ? Math.ceil(message.contentWidth) : 0, timeLabel.width, attachments.width,
                    authorLabel.visible ? authorLabel.width : 0,
                    replyLabel.visible ? replyLabel.width : 0,
                    repliesLabel.visible ? repliesLabel.width : 0,
                    priorityLabel.visible ? priorityLabel.width : 0,
                    reactionRow.visible ? reactionRow.width : 0,
                    cards.visible ? cards.width : 0,
                    callCard.visible ? callCard.width : 0) + 2 * padding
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

            MouseArea {
                anchors.fill: parent
                onClicked: root.authorClicked()
            }
        }

        PriorityLabel {
            id: priorityLabel

            priority: root.priority
        }

        Label {
            id: replyLabel

            width: Math.min(implicitWidth, root.textMaxWidth)
            text: "\u21AA " + root.replyText
            truncationMode: TruncationMode.Fade
            font.pixelSize: Theme.fontSizeExtraSmall
            font.italic: true
            color: Theme.secondaryColor
            visible: root.replyText.length > 0

            MouseArea {
                anchors.fill: parent
                onClicked: root.threadClicked()
            }
        }

        Column {
            id: attachments

            spacing: Theme.paddingSmall

            Repeater {
                model: root.files

                PostAttachment {
                    file: modelData
                    download: root.downloads[modelData.id]
                    maxWidth: root.textMaxWidth
                    onClicked: root.fileClicked(modelData)
                    onPictureClicked: root.pictureClicked(modelData)
                    onPressAndHold: root.pictureHeld()
                }
            }
        }

        CallCard {
            id: callCard

            title: root.call ? root.call.title : ""
            subtitle: root.call ? root.call.subtitle : ""
            active: !!root.call && root.call.active
            maxWidth: root.textMaxWidth
            visible: !!root.call
        }

        // Always as wide as the bubble may get, and the bubble as wide as the
        // lines turn out. A width that follows implicitWidth goes in circles:
        // both change when emoji pictures are loaded and lines wrap.
        Label {
            id: message

            width: root.textMaxWidth
            horizontalAlignment: Text.AlignLeft
            text: root.html
            textFormat: Text.StyledText
            wrapMode: Text.Wrap
            linkColor: Theme.highlightColor
            color: Theme.primaryColor
            visible: text.length > 0
            onLinkActivated: root.linkActivated(link)
        }

        Item {
            width: 1
            height: Theme.paddingSmall
            visible: cards.visible && message.visible
        }

        Column {
            id: cards

            spacing: Theme.paddingMedium
            visible: root.messageAttachments.length > 0

            Repeater {
                model: root.messageAttachments

                AttachmentCard {
                    attachment: modelData
                    maxWidth: root.textMaxWidth
                    onActionClicked: root.attachmentAction(action)
                    onLinkActivated: root.linkActivated(link)
                }
            }
        }

        Label {
            id: repliesLabel

            width: Math.min(implicitWidth, root.textMaxWidth)
            height: implicitHeight + Theme.paddingMedium // easier to hit
            verticalAlignment: Text.AlignVCenter
            text: "\u21A9 " + (root.replyCount === 1 ? qsTr("1 reply")
                                                     : qsTr("%1 replies").arg(root.replyCount))
            truncationMode: TruncationMode.Fade
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.highlightColor
            visible: root.replyCount > 0

            MouseArea {
                anchors.fill: parent
                onClicked: root.threadClicked()
            }
        }

        Label {
            id: timeLabel

            x: parent.width - width
            text: root.timeText
            font.pixelSize: Theme.fontSizeTiny
            color: Theme.secondaryColor
        }
    }

    // The reactions lie over the top right corner, half outside the bubble;
    // the first one given is on the right, the next ones to its left.
    Row {
        id: reactionRow

        anchors.right: parent.right
        anchors.rightMargin: root.padding
        y: -height / 2
        layoutDirection: Qt.RightToLeft
        spacing: Theme.paddingSmall / 2
        visible: root.reactions.length > 0

        Repeater {
            model: root.reactions

            ReactionBadge {
                name: modelData.name
                imageUrl: modelData.imageUrl
                count: modelData.count
                own: modelData.own
                onClicked: root.reactionClicked(modelData.name)
                onPressAndHold: root.reactionHeld(modelData.name)
            }
        }
    }
}
