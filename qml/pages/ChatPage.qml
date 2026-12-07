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
// list): "React with emoji" (the emoji picker, then a reaction), "Reply"
// (the next message goes into the message's thread; a bar above the input
// shows what it replies to), "Copy text" (the message as written) and
// "Copy link to message" (its permanent link, postsModel.permalink).
// Tapping a reaction under a message adds or takes away the user's own.
// What is written but not sent stays as a draft, the same on all the
// user's devices (DraftKeeper, drafts), in the channel or in the thread it
// replies to.
// Opened with focusPostId (a mention tapped on the cover), the chat scrolls
// to that message and highlights it for a moment.
import QtQuick 2.0
import Sailfish.Silica 1.0
import Sailfish.Pickers 1.0
import "../components"

Page {
    id: page

    property string channelId
    property string channelName
    property string channelType
    // A message to bring into view, and its time (ms since the epoch).
    property string focusPostId
    property real focusAt
    // The message highlighted for a moment after it was brought into view.
    property string flashPostId
    property string notice // camera or upload problems
    // The message being replied to: { rootId, author, snippet }, or null.
    property var replyTarget: null
    // The message whose menu is open: { postId, rootId, author, snippet }.
    property var menuTarget: null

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
        var target = { rootId: rootId.length > 0 ? rootId : postId, author: author,
                       snippet: snippet }
        draftKeeper.writeIn(target.rootId)
        replyTarget = target
    }

    // A draft in a thread: what it replies to, when that message is loaded.
    function showThread(rootId) {
        if (rootId.length === 0) {
            replyTarget = null
            return
        }
        var message = postsModel.summary(rootId)
        replyTarget = { rootId: rootId, author: message.author || "",
                        snippet: message.snippet || "" }
    }

    function showMessageMenu(message) {
        menuTarget = message
        messageMenu.open()
    }

    function runMessageAction(index) {
        var message = menuTarget
        switch (index) {
        case 0:
            reactTo(message.postId)
            break
        case 1:
            replyTo(message.postId, message.rootId, message.author, message.snippet)
            break
        case 2:
            copy(message.message, qsTr("Text copied"))
            break
        default:
            copy(postsModel.permalink(message.postId), qsTr("Link copied"))
        }
    }

    function copy(text, confirmation) {
        Clipboard.text = text
        Notices.show(confirmation, Notice.Short)
    }

    // Brings a message into view (e.g. a shared file's, from ChannelInfoPage).
    function showMessage(postId, postAt) {
        focusPostId = postId
        postsModel.load(channelId, postId, postAt)
    }

    function askForLink() {
        var dialog = pageStack.push(Qt.resolvedUrl("LinkDialog.qml"))
        dialog.accepted.connect(function() { chatInput.insertLink(dialog.url, dialog.linkText) })
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: {
        postsModel.load(channelId, focusPostId, focusAt)
        attachments.reset(channelId)
        typingWatcher.watch(channelId)
        chatInput.setRich(settings.richTextEditor)
        draftKeeper.start()
    }
    Component.onDestruction: {
        cameraLauncher.stopWaiting()
        typingWatcher.stop()
    }
    onStatusChanged: {
        if (status === PageStatus.Active && !canNavigateForward)
            attachInfoPage()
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
            highlighted: down || model.postId === page.flashPostId
            onClicked: {
                if (!model.system)
                    page.showMessageMenu({ postId: model.postId, rootId: model.rootId,
                                           author: model.author, snippet: model.snippet,
                                           message: model.message })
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

            // "kari is typing..." (live, TypingWatcher).
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: typingWatcher.typingText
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
                        text: !page.replyTarget ? ""
                              : page.replyTarget.author.length > 0
                                ? qsTr("Replying to %1").arg(page.replyTarget.author)
                                : qsTr("Replying in a thread")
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
                    onClicked: {
                        page.replyTarget = null
                        draftKeeper.writeIn("")
                    }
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
                onTyped: typingWatcher.sendTyping(page.replyTarget ? page.replyTarget.rootId : "")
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

    DraftKeeper {
        id: draftKeeper

        store: drafts
        input: chatInput
        files: attachments
        channelId: page.channelId
        active: page.status === PageStatus.Active
        onThreadRestored: page.showThread(rootId)
    }

    Connections {
        target: attachments
        onFailed: page.notice = message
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

    Timer {
        id: flashTimer

        interval: 2500
        onTriggered: page.flashPostId = ""
    }

    Connections {
        target: postsModel
        onFocusFound: {
            listView.positionViewAtIndex(row, ListView.Center)
            page.flashPostId = page.focusPostId
            flashTimer.restart()
        }
        onSent: {
            chatInput.clear()
            attachments.clear()
            page.notice = ""
            page.replyTarget = null
            draftKeeper.messageSent()
        }
        // The messages are there now; a draft may reply to one of them.
        onCountChanged: {
            if (page.replyTarget && page.replyTarget.author.length === 0)
                page.showThread(page.replyTarget.rootId)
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
        actions: [qsTr("React with emoji"), qsTr("Reply"), qsTr("Copy text"),
                  qsTr("Copy link to message")]
        onTriggered: page.runMessageAction(index)
    }
}
