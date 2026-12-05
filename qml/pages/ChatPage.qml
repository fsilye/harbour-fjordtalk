// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The latest messages of a channel or direct message, newest at the bottom,
// as chat bubbles (PostDelegate). Below them the message input (ChatInput):
// a three-line text box with a send button, or the rich text editor. Swipe
// left for ChannelInfoPage. Push up on the input area for the menu at the
// very bottom of the screen: the rich text editor on/off, "Take a photo or
// video" (ProCam or the Sailfish OS camera; CameraLauncher) and "Send media
// or file" (the system picker). Files are uploaded at once but wait as
// thumbnails above the input (AttachmentQueue) and go out with the text on
// Send. Tapping a message opens its menu (an ActionSheet over the page, not
// a ListItem ContextMenu, which does not open reliably in this bottom-to-top
// list): "React with emoji" (the emoji picker, then a reaction) and "Reply"
// (the next message goes into the message's thread; a bar above the input
// shows what it replies to).
// Tapping a reaction under a message adds or takes away the user's own.
import QtQuick 2.0
import Sailfish.Silica 1.0
import Sailfish.Pickers 1.0
import "../components"

Page {
    id: page

    property string channelId
    property string channelName
    property string channelType
    property string notice // camera or upload problems
    // The message being replied to: { rootId, author, snippet }, or null.
    property var replyTarget: null
    // The message whose menu is open: { postId, rootId, author, snippet }.
    property var menuTarget: null
    property real lastTypingSent: 0

    function attachInfoPage() {
        pageStack.pushAttached(Qt.resolvedUrl("ChannelInfoPage.qml"),
                               { channelId: channelId, channelName: channelName,
                                 channelType: channelType })
    }

    function attachSelected(content) {
        var files = []
        for (var i = 0; i < content.count; ++i)
            files.push(content.get(i).url.toString())
        attachments.add(files)
    }

    function askForEmoji() {
        var picker = pageStack.push(Qt.resolvedUrl("EmojiPickerPage.qml"))
        picker.picked.connect(chatInput.insertText)
    }

    function reactTo(postId) {
        var picker = pageStack.push(Qt.resolvedUrl("EmojiPickerPage.qml"))
        picker.picked.connect(function(text, name) { postsModel.addReaction(postId, name) })
    }

    // A reply goes to the thread's first message.
    function replyTo(postId, rootId, author, snippet) {
        replyTarget = { rootId: rootId.length > 0 ? rootId : postId, author: author,
                        snippet: snippet }
    }

    function showMessageMenu(message) {
        menuTarget = message
        messageMenu.open()
    }

    function runMessageAction(index) {
        var message = menuTarget
        if (index === 0)
            reactTo(message.postId)
        else
            replyTo(message.postId, message.rootId, message.author, message.snippet)
    }

    function askForLink() {
        var dialog = pageStack.push(Qt.resolvedUrl("LinkDialog.qml"))
        dialog.accepted.connect(function() { chatInput.insertLink(dialog.url, dialog.linkText) })
    }

    // Tells the others the user is typing, at most every 3 seconds.
    function reportTyping() {
        var now = Date.now()
        if (now - lastTypingSent < 3000)
            return
        lastTypingSent = now
        syncService.sendTyping(accounts.activeId, channelId,
                               replyTarget ? replyTarget.rootId : "")
    }

    function markReadIfVisible() {
        if (status === PageStatus.Active && Qt.application.active)
            channelsModel.markViewed(channelId)
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: {
        postsModel.load(channelId)
        attachments.reset(channelId)
        chatInput.setRich(settings.richTextEditor)
    }
    Component.onDestruction: {
        cameraLauncher.stopWaiting()
        syncService.setViewing("", "")
    }
    // While the chat is on screen, its new messages are read at once
    // (SyncService does not count them, and the server is told).
    onStatusChanged: {
        if (status === PageStatus.Active && !canNavigateForward)
            attachInfoPage()
        if (status === PageStatus.Active)
            syncService.setViewing(accounts.activeId, channelId)
        else if (status === PageStatus.Inactive)
            syncService.setViewing("", "")
    }


    PageHeader {
        id: header

        title: page.channelName
    }

    SilicaListView {
        id: listView

        anchors {
            top: header.bottom
            left: parent.left
            right: parent.right
            bottom: inputArea.top
        }
        clip: true
        model: postsModel
        // Row 0 is the newest message; it sits at the bottom.
        verticalLayoutDirection: ListView.BottomToTop

        PullDownMenu {
            busy: postsModel.busy

            MenuItem {
                text: qsTr("Refresh")
                onClicked: postsModel.load(page.channelId)
            }
        }

        delegate: PostDelegate {
            author: model.author
            avatarUrl: model.avatarUrl
            html: model.html
            files: model.files
            createdAt: model.createdAt
            own: model.own
            system: model.system
            dayStart: model.dayStart
            groupStart: model.groupStart
            groupEnd: model.groupEnd
            replyTo: model.replyTo
            reactions: model.reactions
            onClicked: {
                if (!model.system)
                    page.showMessageMenu({ postId: model.postId, rootId: model.rootId,
                                           author: model.author, snippet: model.snippet })
            }
            onReactionClicked: postsModel.toggleReaction(model.postId, name)
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !postsModel.busy
            text: postsModel.errorText.length > 0 ? qsTr("Could not load messages")
                                                  : qsTr("No messages yet")
            hintText: postsModel.errorText.length > 0 ? postsModel.errorText
                                                      : qsTr("Write the first message below.")
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: listView
        size: BusyIndicatorSize.Large
        running: postsModel.busy && listView.count === 0
    }

    // The input area. Pushing it up opens the menu below it, at the very
    // bottom of the screen.
    SilicaFlickable {
        id: inputArea

        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        height: inputColumn.height
        contentHeight: height

        Rectangle {
            anchors.fill: parent
            color: Theme.rgba(Theme.highlightDimmerColor, 0.6)

            Rectangle {
                width: parent.width
                height: 1
                color: Theme.rgba(Theme.primaryColor, 0.2)
            }
        }

        Column {
            id: inputColumn

            width: parent.width
            spacing: Theme.paddingSmall

            Item {
                width: parent.width
                height: Theme.paddingSmall
            }

            // "kari is typing..." (live).
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: postsModel.typingText
                truncationMode: TruncationMode.Fade
                font.pixelSize: Theme.fontSizeExtraSmall
                font.italic: true
                color: Theme.secondaryHighlightColor
                visible: text.length > 0
            }

            AttachmentStrip {
                width: parent.width
                model: attachments
                visible: attachments.count > 0
                onRemoveRequested: attachments.remove(key)
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: page.notice.length > 0 ? page.notice
                                             : listView.count > 0 ? postsModel.errorText : ""
            }

            // What the next message replies to.
            Item {
                width: parent.width
                height: visible ? replyColumn.height + Theme.paddingSmall : 0
                visible: page.replyTarget !== null

                Rectangle {
                    x: Theme.horizontalPageMargin
                    width: Theme.paddingSmall / 2
                    height: replyColumn.height
                    color: Theme.highlightColor
                }

                Column {
                    id: replyColumn

                    x: Theme.horizontalPageMargin + Theme.paddingMedium
                    width: parent.width - x - closeReply.width - Theme.horizontalPageMargin

                    Label {
                        width: parent.width
                        text: page.replyTarget ? qsTr("Replying to %1").arg(page.replyTarget.author)
                                               : ""
                        truncationMode: TruncationMode.Fade
                        font.pixelSize: Theme.fontSizeExtraSmall
                        color: Theme.highlightColor
                    }

                    Label {
                        width: parent.width
                        text: page.replyTarget ? page.replyTarget.snippet : ""
                        truncationMode: TruncationMode.Fade
                        font.pixelSize: Theme.fontSizeExtraSmall
                        color: Theme.secondaryColor
                    }
                }

                IconButton {
                    id: closeReply

                    anchors.right: parent.right
                    anchors.rightMargin: Theme.horizontalPageMargin - Theme.paddingMedium
                    anchors.verticalCenter: replyColumn.verticalCenter
                    icon.source: "image://theme/icon-m-clear"
                    onClicked: page.replyTarget = null
                }
            }

            ChatInput {
                id: chatInput

                width: parent.width
                busy: postsModel.sending
                hasAttachments: attachments.ready
                attachmentsBusy: attachments.uploading
                onSendRequested: postsModel.send(text, attachments.fileIds(),
                                                 page.replyTarget ? page.replyTarget.rootId : "")
                onLinkRequested: page.askForLink()
                onEmojiRequested: page.askForEmoji()
                onTyped: page.reportTyping()
            }

            Item {
                width: parent.width
                height: Theme.paddingSmall
            }
        }

        PushUpMenu {
            busy: attachments.uploading

            MenuItem {
                text: settings.richTextEditor ? qsTr("Simple text editor") : qsTr("Rich text editor")
                onClicked: settings.richTextEditor = !settings.richTextEditor
            }

            MenuItem {
                text: qsTr("Take a photo or video")
                onClicked: {
                    page.notice = ""
                    cameraLauncher.openCamera()
                }
            }

            MenuItem {
                text: qsTr("Send media or file")
                enabled: attachments.count < 10
                onClicked: pageStack.push(mediaPicker)
            }
        }
    }

    Connections {
        target: attachments
        onFailed: page.notice = message
    }

    // Live: new messages from others, and coming back to the app.
    Connections {
        target: postsModel
        onReceived: page.markReadIfVisible()
    }

    Connections {
        target: Qt.application
        onActiveChanged: page.markReadIfVisible()
    }

    Connections {
        target: settings
        onRichTextEditorChanged: chatInput.setRich(settings.richTextEditor)
    }

    Connections {
        target: cameraLauncher
        onFailed: page.notice = message
        onCapturesFound: attachments.add(files)
    }

    Connections {
        target: postsModel
        onSent: {
            chatInput.clear()
            attachments.clear()
            page.notice = ""
            page.replyTarget = null
        }
    }

    // Sailfish OS' own picker: browse pictures and videos (and other
    // content) and pick one or more.
    Component {
        id: mediaPicker

        MultiContentPickerDialog {
            title: qsTr("Send media or file")
            onAccepted: page.attachSelected(selectedContent)
        }
    }

    // The menu of a tapped message.
    ActionSheet {
        id: messageMenu

        anchors.fill: parent
        title: page.menuTarget ? page.menuTarget.author : ""
        subtitle: page.menuTarget ? page.menuTarget.snippet : ""
        actions: [qsTr("React with emoji"), qsTr("Reply")]
        onTriggered: page.runMessageAction(index)
    }
}
