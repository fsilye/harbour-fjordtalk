// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    PostDelegate - one chat message as a ChatBubble: the user's own messages
    on the right in the highlight color, others on the left. In a group of
    messages by the same person, the name is shown in the first bubble and
    the profile picture (when uploaded) next to the last. A DaySeparator
    comes before the first message of a day. System messages ("joined the
    channel") are centred italic text without a bubble, and so is a reminder
    to mention an AI agent (AgentReminder). Links open in the web browser.

    Properties:
        author (string)     - username of the writer.
        avatarUrl (url)     - the writer's profile picture; empty for none.
        call (var)          - a Calls post: { title, subtitle, active } for a
                              CallCard in the bubble; null for other posts.
        authorStatus (string) - the writer's status, as a StatusDot by the
                            picture when it is shown; empty for none.
        html (string)       - the message as Qt StyledText.
        files (var)         - attached files (PostsModel's "files" role).
        messageAttachments (var) - from integrations, see ChatBubble.
        downloads (var)     - by file id, see PostAttachment's download.
        createdAt (date)    - when it was sent.
        own (bool)          - written by the logged-in user.
        system (bool)       - a system message.
        dayStart (bool)     - first message of its day.
        groupStart (bool)   - first (oldest) message of a group.
        groupEnd (bool)     - last (newest) message of a group.
        replyTo (string)    - "author: words" when the message replies to another.
        reactions (var)     - emoji reactions, see ChatBubble.
        replyCount (int)    - how many replies it has.
        priority (string)   - "important", "urgent" or empty.
        edited (bool)       - changed after it was sent; shown before the time.
        saved (bool)        - the user has saved it; likewise.
        reminder (var)      - {agent, agentName, targetId} when it is an
                              AgentReminder (PostsModel's "reminder" role).
        loopInState (string) - of the reminder, see AgentReminder.

    Signals: reactionClicked(string name), reactionHeld(string name) (to see
    who reacted), attachmentAction(var action) (a button or menu of a
    message attachment), fileClicked(var file),
    pictureClicked(var file), threadClicked(),
    authorClicked() (the name or profile picture, to see the profile),
    loopIn() (from the reminder); clicked() and the menu as ListItem.

    Example:
        delegate: PostDelegate {
            author: model.author
            avatarUrl: model.avatarUrl
            html: model.html
            createdAt: model.createdAt
            groupStart: model.groupStart
            groupEnd: model.groupEnd
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0
import "." // the FontScale singleton needs an explicit import

ListItem {
    id: root

    property string author
    property string avatarUrl
    property string authorStatus
    property var call: null
    property string html
    property var files: []
    property var messageAttachments: []
    property var downloads: ({})
    property var createdAt
    property bool own
    property bool system
    property bool dayStart
    property bool groupStart: true
    property bool groupEnd: true
    property string replyTo
    property var reactions: []
    property int replyCount
    property string priority
    property bool edited
    property bool saved
    property var reminder: null
    property string loopInState

    signal reactionClicked(string name)
    signal reactionHeld(string name)
    signal attachmentAction(var action)
    signal fileClicked(var file)
    signal pictureClicked(var file)
    signal threadClicked()
    signal authorClicked()
    signal loopIn()

    readonly property real avatarSize: Theme.iconSizeMedium * 0.8 * FontScale.factor

    function timeText() {
        var parts = [Qt.formatTime(createdAt, Qt.DefaultLocaleShortDate)]
        if (edited)
            parts.unshift(qsTr("Edited"))
        if (saved)
            parts.unshift(qsTr("Saved"))
        return parts.join(" · ")
    }

    contentHeight: column.height

    Column {
        id: column

        width: parent.width

        DaySeparator {
            width: parent.width
            date: root.createdAt
            visible: root.dayStart
        }

        Item {
            width: parent.width
            height: systemLabel.height + 2 * Theme.paddingSmall
            visible: root.system

            Label {
                id: systemLabel

                x: Theme.horizontalPageMargin
                y: Theme.paddingSmall
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: root.html
                textFormat: Text.StyledText
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: Theme.fontSizeExtraSmall
                font.italic: true
                color: Theme.secondaryColor
            }
        }

        AgentReminder {
            width: parent.width
            agent: root.reminder ? root.reminder.agent : ""
            agentName: root.reminder ? root.reminder.agentName : ""
            state: root.loopInState
            visible: !!root.reminder
            onLoopIn: root.loopIn()
        }

        Item {
            width: parent.width
            height: bubble.reactionOverlap + bubble.height
                    + (root.groupEnd ? Theme.paddingLarge : Theme.paddingSmall)
            visible: !root.system && !root.reminder

            Avatar {
                anchors.left: parent.left
                anchors.leftMargin: Theme.horizontalPageMargin
                anchors.bottom: bubble.bottom
                source: root.groupEnd && !root.own ? root.avatarUrl : ""
                size: root.avatarSize

                MouseArea {
                    anchors.fill: parent
                    enabled: root.groupEnd && !root.own
                    onClicked: root.authorClicked()
                }
            }

            // Where the picture is, or would be: the status dot sits on its
            // corner, also for someone without a picture.
            Item {
                id: avatarBox

                anchors.left: parent.left
                anchors.leftMargin: Theme.horizontalPageMargin
                anchors.bottom: bubble.bottom
                width: root.avatarSize
                height: width
            }

            StatusDot {
                target: avatarBox
                status: root.groupEnd && !root.own ? root.authorStatus : ""
            }

            ChatBubble {
                id: bubble

                x: root.own ? parent.width - width - Theme.horizontalPageMargin
                            : Theme.horizontalPageMargin + root.avatarSize + Theme.paddingMedium
                y: reactionOverlap // room for the reactions above
                maxWidth: parent.width * 0.8 - root.avatarSize
                author: root.author
                showAuthor: root.groupStart && !root.own
                html: root.html
                call: root.call
                files: root.files
                messageAttachments: root.messageAttachments
                downloads: root.downloads
                timeText: root.timeText()
                own: root.own
                replyText: root.replyTo
                replyCount: root.replyCount
                priority: root.priority
                reactions: root.reactions
                onLinkActivated: Qt.openUrlExternally(link)
                onFileClicked: root.fileClicked(file)
                onPictureClicked: root.pictureClicked(file)
                onPictureHeld: root.clicked(null)
                onReactionClicked: root.reactionClicked(name)
                onReactionHeld: root.reactionHeld(name)
                onAttachmentAction: root.attachmentAction(action)
                onThreadClicked: root.threadClicked()
                onAuthorClicked: root.authorClicked()
            }
        }
    }
}
