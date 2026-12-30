// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The latest messages of a channel or direct message, newest at the bottom,
// as chat bubbles (PostDelegate). Below them the message input (ChatInput):
// a three-line text box with a send button, or the rich text editor. Swipe
// left for ChannelInfoPage. Below the text box is the tool row (0.45):
// Attach opens a panel with "Take a photo or video" (ProCam or the Sailfish
// OS camera; CameraLauncher), "Pictures and videos" and "File" (the system
// pickers; the latter for any file) and, with the option for it in Settings,
// "From Nextcloud" (NextcloudFilesPage, which adds a link to the text).
// Camera takes a photo or video at once. Files are uploaded at once but wait
// as thumbnails above the input (AttachmentQueue) and go out with the text
// on Send. AI opens RewritePage when the server has AI agents. Later
// (ScheduleDialog) is there when the server has scheduled messages
// (scheduledPosts), and Important ("Message priority", not for replies) when
// it has message priority; a chosen one is shown above the input. Call
// starts or joins a call when the server has Calls 2.x (the rich text
// editor is turned on and off in Settings). Push up on the input area for the
// menu at the very bottom of the screen with what is used now and then:
// "Run a skill" (SkillsPage, when the server has AI agents with skills) puts
// a skill's text in the message, after the agent's @name; "Undo the
// rewrite" and "Summarize". Tapping a
// message opens its menu (an ActionSheet over the page, not
// a ListItem ContextMenu, which does not open reliably in this bottom-to-top
// list): "React with emoji" (the emoji picker, then a reaction), "Reply"
// (the next message goes into the message's thread; a bar above the input
// shows what it replies to), for the user's own messages "Edit"
// (EditMessagePage) and "Delete" (after a moment to regret it), for others'
// "Mark as unread", then "Save message" (savedPosts; listed on
// SavedMessagesPage), "Copy text" (the message as written) and "Copy link to
// message" (its permanent link, postsModel.permalink). An AI agent's answer
// the user asked for starts with "Stop the answer" while it is written, and
// in a direct chat with "Regenerate the answer" when it is finished. Typing
// "@" suggests the agents first. When the user answers an agent in a thread
// without mentioning it, the server's reminder (AgentReminder) can bring the
// agent in. With agents, outside the chat with one, the push-up menu has
// "Summarize" (SummarizePage) and the menu of a message in a thread
// "Summarize the thread" (summaries); the summary then opens on AgentPage.
// With agents the tool row also has AI (RewritePage: rewrite the message,
// or write one while nothing is written), and the push-up menu "Undo the
// rewrite" after.
// Which actions a message has follows Mattermost Mobile
// (app/screens/post_options, Copyright (c) 2015-present Mattermost, Inc.,
// Apache-2.0).
// Live: new, edited and deleted messages show at once (typingWatcher →
// postsModel). At the bottom of the chat new messages scroll in; further up
// the view stays and a button leads down to them. What arrives while the
// chat is on screen counts as read, unless the user marked it as unread.
// Tapping a PDF or Markdown file shows it (PdfPage, MarkdownPage). Other files
// are saved to Downloads, and then opened (fileDownloads); documents and
// pictures are saved from the message's menu.
// Tapping a reaction under a message adds or takes away the user's own.
// What is written but not sent stays as a draft, the same on all the
// user's devices (DraftKeeper, drafts), in the channel or in the thread it
// replies to.
// While "@name", "~channel" or ":emoji" is being written, what it can be is
// listed right above the input area (suggestions, SuggestionList); so are
// the server's slash commands when the message starts with "/", and then
// what the server suggests for the command. Sending such a message runs the
// command (commandRunner) instead of posting it; its answer shows in the
// chat (only to the user), /join and /msg open the chat they lead to, and
// /leave goes back to the chat list.
// Messages from integrations (polls from /poll) have message attachments
// (AttachmentCard) with buttons and menus; they run with integrations, a
// menu's option picked in an ActionSheet. Dialogs the integration opens
// are sent for this chat (integrations.setChat when the page is active).
// Scrolling up loads older messages. A message's replies open on a page of
// their own: tapping "2 replies" in it, the line in a reply that tells what it
// replies to, or "Read messages threaded" in the menu pushes this page again, with
// threadId. It then shows only that thread (threadPosts), everything written
// goes there, and the chat stays open behind it ("Back to the chat" on top).
// Opened with focusPostId (a mention tapped on the cover, a saved message),
// the chat scrolls to that message and highlights it for a moment. When it
// is so old that only the messages around it are loaded (postsModel.excerpt),
// a button leads to the latest ones.
import QtQuick 2.0
import Sailfish.Silica 1.0
import Sailfish.Pickers 1.0
import "../components"

Page {
    id: page

    property string channelId
    property string channelName
    property string channelType
    property string teamId // empty when not opened from a team's list
    // Only this thread (its first message's id), and the chat behind it.
    property string threadId
    property var chat: null
    readonly property bool inThread: threadId.length > 0
    // A Calls 2.x server: the Calls test page can join this chat's call.
    // Mattermost Calls 2.x (LiveKit) on the server: calls can be started or
    // joined from the chat (0.49, mockup K1), not from a thread.
    readonly property bool callable: !inThread && calls.available && calls.transport === "livekit"
    readonly property bool callHere: calls.revision >= 0 && calls.inCall(channelId)
    readonly property bool inThisCall: calls.current.active === true
                                       && calls.current.channelId === channelId
    // A direct message's other user, for their status under the name. Read
    // again when the chat list has loaded: a chat opened from a
    // notification may come first.
    readonly property string partnerId: channelType === "D"
                                        && (channelsModel.busy || channelsModel.count >= 0)
                                        ? channelsModel.partnerOf(channelId) : ""
    readonly property string partnerStatus: partnerId.length > 0 && userStatuses.revision >= 0
                                            ? userStatuses.track(partnerId) : ""
    readonly property var posts: inThread ? threadPosts : postsModel
    readonly property var uploads: inThread ? threadAttachments : attachments
    property bool threadOpen // on top of this chat
    property bool threadGone // deleted while it was open
    // A message to bring into view, and its time (ms since the epoch).
    property string focusPostId
    property real focusAt
    // The message highlighted for a moment after it was brought into view.
    property string flashPostId
    property string notice // camera, upload or download problems
    // The message attachment menu being chosen from: { postId, action }.
    property var attachmentTarget: null
    // The message being replied to: { rootId, author, snippet }, or null.
    property var replyTarget: null
    // The thread that the next message goes to, or empty.
    readonly property string rootId: inThread ? threadId : replyTarget ? replyTarget.rootId : ""
    // What this page waits for, as a thread and its chat share these.
    property bool awaitingCamera
    property bool scheduling
    // The attach panel below the tool row is open.
    property bool attachOpen
    // The message whose menu is open: { postId, rootId, author, snippet,
    // message, own, files, saved, replyCount }.
    property var menuTarget: null
    property var menuActions: []
    // Of the message being written: "important", "urgent" or empty.
    readonly property string priority: serverFeatures.messagePriority && rootId.length === 0
                                       ? draftKeeper.priority : ""
    readonly property var priorities: ["", "important", "urgent"]
    property int watchTicket
    readonly property bool appActive: Qt.application.active
    readonly property bool inUse: appActive && status === PageStatus.Active
    // For harbour-fjordtalk.qml: its messages need no notification.
    readonly property string shownChannelId: inUse ? channelId : ""
    // The newest message is in view; new ones scroll in.
    property bool following: true
    // New messages below what the user is reading.
    property bool newBelow
    // Others' messages that the server does not know as read yet.
    property bool unseen
    // The user marked the chat as unread: it stays so until opened again.
    property bool keptUnread
    // When the user last read the chat before opening it, if it had unread
    // messages; for SummarizePage.
    property real unreadSince
    // The agents can sum up this chat (summaries).
    readonly property bool summarizable: agentsModel.count > 0
                                         && !agentsModel.isAgentChat(channelId)
    property bool summaryAsked // of a thread, from this page
    property bool commandAsked // a slash command runs from this page
    // The message as it was before RewritePage changed it; see undoRewrite().
    property string beforeRewrite
    property bool rewritten

    // ProCam or the Sailfish OS camera; what is captured is attached.
    function takePhoto() {
        attachOpen = false
        notice = ""
        awaitingCamera = true
        cameraLauncher.openCamera()
    }

    function statusText(status) {
        switch (status) {
        case "online": return qsTr("Online")
        case "away": return qsTr("Away")
        case "dnd": return qsTr("Do Not Disturb")
        case "offline": return qsTr("Offline")
        }
        return ""
    }

    function attachInfoPage() {
        if (inThread)
            return
        pageStack.pushAttached(Qt.resolvedUrl("ChannelInfoPage.qml"),
                               { channelId: channelId, channelName: channelName,
                                 channelType: channelType, teamId: teamId })
    }

    // The writer of a message: in a direct message the info page on the
    // right tells about them already; elsewhere their profile.
    function showAuthor(userId) {
        if (channelType === "D" && !inThread && canNavigateForward)
            pageStack.navigateForward()
        else
            pageStack.push(Qt.resolvedUrl("UserProfilePage.qml"),
                           { userId: userId, teamId: teamId })
    }

    function attachSelected(content) {
        notice = ""
        var files = []
        for (var i = 0; i < content.count; ++i)
            files.push(content.get(i).url.toString())
        uploads.add(files)
    }

    function askForEmoji() {
        var picker = pageStack.push(Qt.resolvedUrl("EmojiPickerPage.qml"))
        picker.picked.connect(chatInput.insertText)
    }

    // For the @name, ~channel or :emoji: being written.
    function suggest() {
        if (inUse)
            suggestions.setChat(channelId, channelType, teamId, rootId)
        suggestions.search(inUse ? chatInput.wordTrigger : "", chatInput.wordTerm)
    }

    // A button, or a menu (its option is picked first), of a message attachment.
    function runAttachmentAction(postId, action) {
        if (action.type !== "select") {
            integrations.runAction(postId, action.id, action.cookie, "")
            return
        }
        attachmentTarget = { postId: postId, action: action }
        optionMenu.open()
    }

    function runAttachmentOption(index) {
        var target = attachmentTarget
        integrations.runAction(target.postId, target.action.id, target.action.cookie,
                               target.action.options[index].value)
    }

    // Who reacted on the message; emojiName: the emoji to show first ("" = all).
    function showReactions(postId, emojiName) {
        pageStack.push(Qt.resolvedUrl("ReactionsPage.qml"),
                       { postId: postId, posts: posts, teamId: teamId, emojiName: emojiName })
    }

    function reactTo(postId) {
        var picker = pageStack.push(Qt.resolvedUrl("EmojiPickerPage.qml"))
        picker.picked.connect(function(text, name) { posts.addReaction(postId, name) })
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
        if (rootId.length === 0 || inThread) {
            replyTarget = null
            return
        }
        var message = posts.summary(rootId)
        replyTarget = { rootId: rootId, author: message.author || "",
                        snippet: message.snippet || "" }
    }

    function openThread(threadRootId, focusId) {
        if (inThread)
            return
        draftKeeper.leaveThread(threadRootId)
        threadOpen = true
        pageStack.push(Qt.resolvedUrl("ChatPage.qml"),
                       { threadId: threadRootId, channelId: channelId,
                         channelName: channelName, channelType: channelType,
                         teamId: teamId, focusPostId: focusId, chat: page })
    }

    // The message itself, or the thread it is a reply in.
    function openThreadOf(message) {
        if (message.rootId.length > 0)
            openThread(message.rootId, message.postId)
        else
            openThread(message.postId, "")
    }

    function loadMessages() {
        if (inThread)
            posts.loadThread(channelId, threadId, focusPostId)
        else
            posts.load(channelId, focusPostId, focusAt)
    }

    // Changes made in the thread are in the chat too.
    function backFromThread() {
        if (!threadOpen)
            return
        threadOpen = false
        posts.catchUp()
    }

    // A tapped file: show it (PDF, Markdown), save it, cancel that, or open it.
    function useFile(file) {
        notice = ""
        var download = fileDownloads.states[file.id]
        if (download && download.busy)
            fileDownloads.cancel(file.id)
        else if (file.viewer)
            pageStack.push(Qt.resolvedUrl(file.viewer === "pdf" ? "PdfPage.qml"
                                                                : "MarkdownPage.qml"),
                           { file: file })
        else if (fileDownloads.isSaved(file.id))
            openFile(file)
        else
            fileDownloads.save(file.id, file.name, file.size)
    }

    function openFile(file) {
        if (!fileDownloads.isPackage(file.id)) {
            fileDownloads.open(file.id)
            return
        }
        var dialog = pageStack.push(Qt.resolvedUrl("OpenPackageDialog.qml"),
                                    { fileName: file.name })
        dialog.accepted.connect(function() { fileDownloads.open(file.id) })
    }

    function unsavedFiles(files) {
        return files.filter(function(file) { return !fileDownloads.isSaved(file.id) })
    }

    function saveFiles(files) {
        notice = ""
        unsavedFiles(files).forEach(function(file) {
            fileDownloads.save(file.id, file.name, file.size)
        })
    }

    function showMessageMenu(message) {
        menuTarget = message
        menuActions = messageActions(message)
        messageMenu.open()
    }

    // The names of the actions, see actionText() and runMessageAction().
    function messageActions(message) {
        var actions = answerActions(message).concat(["react"])
        if ((message.reactions || []).length > 0)
            actions.push("reactions")
        if (!inThread)
            actions.push("reply")
        actions = actions.concat(threadActions(message))
        if (message.own)
            actions.push("edit", "delete")
        else
            actions.push("unread")
        if (unsavedFiles(message.files).length > 0)
            actions.push("saveFiles")
        actions.push(message.saved ? "unsave" : "save", "copyText", "copyLink")
        return actions
    }

    // For a message in a thread.
    function threadActions(message) {
        if (!inThread && message.rootId.length === 0 && message.replyCount === 0
                && !posts.hasReplies(message.postId))
            return []
        var actions = inThread ? [] : ["thread"]
        return summarizable ? actions.concat(["summarizeThread"]) : actions
    }

    // Only the user who asked the agent may stop it; as in Mattermost, an
    // answer is written anew only in a direct chat.
    function answerActions(message) {
        if (!message.asked)
            return []
        if (agentAnswers.isBusy(message.postId))
            return ["stopAnswer"]
        return message.regenerable && channelType === "D" ? ["regenerate"] : []
    }

    // Of the actions with an AI agent; else empty.
    function agentActionText(action) {
        switch (action) {
        case "stopAnswer": return qsTr("Stop the answer")
        case "regenerate": return qsTr("Regenerate the answer")
        case "summarizeThread": return qsTr("Summarize the thread")
        default: return ""
        }
    }

    function actionText(action) {
        return agentActionText(action) || chatActionText(action)
    }

    function chatActionText(action) {
        switch (action) {
        case "react": return qsTr("React with emoji")
        case "reactions": return qsTr("See who reacted")
        case "reply": return qsTr("Reply")
        case "thread": return qsTr("Read messages threaded")
        case "edit": return qsTr("Edit")
        case "delete": return qsTr("Delete")
        case "unread": return qsTr("Mark as unread")
        case "saveFiles": return qsTr("Save to Downloads")
        case "save": return qsTr("Save message")
        case "unsave": return qsTr("Remove from saved messages")
        case "copyText": return qsTr("Copy text")
        default: return qsTr("Copy link to message")
        }
    }

    // Whether it was one of the actions with an AI agent.
    function runAgentAction(action, message) {
        switch (action) {
        case "stopAnswer": agentAnswers.stop(message.postId); return true
        case "regenerate": agentAnswers.regenerate(message.postId); return true
        case "summarizeThread": summarizeThread(message); return true
        default: return false
        }
    }

    function runMessageAction(action, message) {
        if (!runAgentAction(action, message))
            runChatAction(action, message)
    }

    // Whether the user may edit or delete it is up to the server, see
    // EditMessagePage and actionFailed.
    function runChatAction(action, message) {
        switch (action) {
        case "react": return reactTo(message.postId)
        case "reactions": return showReactions(message.postId, "")
        case "reply": return replyTo(message.postId, message.rootId, message.author, message.snippet)
        case "thread": return openThreadOf(message)
        case "edit": return editMessage(message)
        case "delete": return deleteMessage(message.postId)
        case "unread": return markUnread(message.postId)
        case "saveFiles": return saveFiles(message.files)
        case "save": return savedPosts.setSaved(message.postId, true)
        case "unsave": return savedPosts.setSaved(message.postId, false)
        case "copyText": return copy(message.message, qsTr("Text copied"))
        default: return copy(posts.permalink(message.postId), qsTr("Link copied"))
        }
    }

    function summarizeThread(message) {
        notice = ""
        summaryAsked = true
        Notices.show(qsTr("Asking %1 for a summary...").arg(agentsModel.chosenName), Notice.Short)
        summaries.summarizeThread(message.rootId.length > 0 ? message.rootId : message.postId)
    }

    function openSummary(agentId, chatId, postId) {
        summaryAsked = false
        agentChat.showConversation(agentId, chatId, postId)
        pageStack.push(Qt.resolvedUrl("AgentPage.qml"))
    }

    function askForRewrite() {
        chatInput.commit()
        pageStack.push(Qt.resolvedUrl("RewritePage.qml"),
                       { target: page, message: chatInput.content() })
    }

    // From RewritePage.
    function useRewrite(text) {
        beforeRewrite = chatInput.content()
        chatInput.setText(text)
        draftKeeper.noteEdit()
        rewritten = true
    }

    function undoRewrite() {
        chatInput.setText(beforeRewrite)
        draftKeeper.noteEdit()
        rewritten = false
    }

    function askForSummary() {
        chatInput.commit()
        pageStack.push(Qt.resolvedUrl("SummarizePage.qml"),
                       { channelId: channelId, channelName: channelName, teamId: teamId,
                         unreadSince: unreadSince })
    }

    function editMessage(message) {
        pageStack.push(Qt.resolvedUrl("EditMessagePage.qml"),
                       { posts: posts, postId: message.postId, message: message.message,
                         hasFiles: message.files.length > 0 })
    }

    function deleteMessage(postId) {
        Remorse.popupAction(page, posts.hasReplies(postId)
                                  ? qsTr("Deleting the message and its replies")
                                  : qsTr("Deleting the message"),
                            function() { posts.remove(postId) })
    }

    function stopReplying() {
        replyTarget = null
        draftKeeper.writeIn("")
    }

    function copy(text, confirmation) {
        Clipboard.text = text
        Notices.show(confirmation, Notice.Short)
    }

    function showLatest() {
        listView.positionViewAtBeginning()
        following = true
        newBelow = false
    }

    function noteScrolled() {
        following = listView.atYEnd
        if (following)
            newBelow = false
    }

    function markSeen() {
        if (inThread || !unseen || !inUse || keptUnread)
            return
        unseen = false
        channelsModel.markViewed(channelId)
    }

    function markUnread(postId) {
        keptUnread = true
        if (chat)
            chat.keptUnread = true
        posts.markUnread(postId)
    }

    function loadOlderIfNear() {
        if (listView.nearOldest)
            posts.loadOlder()
    }

    // Brings a message into view (e.g. a shared file's, from ChannelInfoPage).
    function showMessage(postId, postAt) {
        focusPostId = postId
        following = false
        posts.load(channelId, postId, postAt)
    }

    function askForLink() {
        var dialog = pageStack.push(Qt.resolvedUrl("LinkDialog.qml"))
        dialog.accepted.connect(function() { chatInput.insertLink(dialog.url, dialog.linkText) })
    }

    // The message as it is when the time has been chosen.
    function askForTime() {
        chatInput.commit()
        notice = ""
        if (uploads.uploading) {
            Notices.show(qsTr("The files are still being uploaded"), Notice.Short)
        } else if (chatInput.content().trim().length === 0 && !uploads.ready) {
            Notices.show(qsTr("Write the message first"), Notice.Short)
        } else {
            var dialog = pageStack.push(Qt.resolvedUrl("ScheduleDialog.qml"))
            dialog.accepted.connect(function() { schedule(dialog.when) })
        }
    }

    function schedule(when) {
        scheduling = true
        scheduledPosts.schedule(channelId, rootId,
                                chatInput.content(), uploads.fileIds(), when.getTime(),
                                priority)
    }

    function priorityText(name) {
        switch (name) {
        case "important": return qsTr("Important")
        case "urgent": return qsTr("Urgent")
        default: return qsTr("Standard")
        }
    }

    // A message that starts with "/" is a command for the server.
    function send(text) {
        if (!commandRunner.isCommand(text)) {
            posts.send(text, uploads.fileIds(), rootId, priority)
            return
        }
        notice = ""
        commandAsked = true
        commandRunner.run(text, channelId, channelType, teamId, rootId)
    }

    // Attached files stay for the next message.
    function commandDone(trigger) {
        commandAsked = false
        chatInput.clear()
        notice = ""
        draftKeeper.messageSent()
        if (trigger === "/leave")
            backToList()
    }

    // A chat a command led to, such as /join or /msg.
    function openChat(channelId, name, type, teamId) {
        channelsModel.refresh()
        pageStack.push(Qt.resolvedUrl("ChatPage.qml"),
                       { channelId: channelId, channelName: name, channelType: type,
                         teamId: teamId.length > 0 ? teamId : page.teamId })
    }

    function backToList() {
        var list = pageStack.find(function(p) { return p.objectName === "channelsPage" })
        if (list) {
            pageStack.pop(list)
            channelsModel.load(list.teamId)
        } else {
            pageStack.pop()
        }
    }

    // The message is on its way, or kept by the server for later.
    function startAfresh() {
        chatInput.clear()
        uploads.clear()
        notice = ""
        replyTarget = null
        rewritten = false
        draftKeeper.messageSent()
    }

    // From SkillsPage; here a skill is never sent by itself.
    function runSkill(text) {
        useSkill(text)
    }

    // From SkillsPage. Outside the direct chat with the agent, the agent is
    // mentioned first, as in Mattermost's webapp.
    function useSkill(text) {
        var mention = agentsModel.isAgentChat(channelId) ? "" : "@" + agentsModel.chosenUsername + " "
        var written = chatInput.content()
        chatInput.setText(written.trim().length > 0 ? written + "\n\n" + mention + text : mention + text)
        draftKeeper.noteEdit()
    }

    function askForNextcloudFile() {
        chatInput.commit()
        var files = pageStack.push(Qt.resolvedUrl("NextcloudFilesPage.qml"))
        files.linkCreated.connect(function(url, name) {
            chatInput.addLink(url, name)
            pageStack.pop(page)
        })
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: {
        following = focusPostId.length === 0
        unreadSince = channelsModel.unreadSince(channelId)
        loadMessages()
        uploads.reset(channelId)
        if (!inThread) // else the chat does it
            watchTicket = typingWatcher.watch(channelId)
        chatInput.setRich(settings.richTextEditor)
        draftKeeper.start()
        savedPosts.refresh()
        serverFeatures.check()
        if (!inThread)
            calls.refreshChannel(channelId)
        if (agentsModel.count > 0)
            skills.load()
    }
    Component.onDestruction: {
        if (commandAsked && commandRunner.busy)
            commandRunner.cancel()
        if (awaitingCamera || !inThread)
            cameraLauncher.stopWaiting()
        if (inThread)
            threadPosts.clear()
        else
            typingWatcher.leave(watchTicket)
    }
    onInUseChanged: {
        markSeen()
        suggest()
    }
    onAppActiveChanged: {
        if (!appActive)
            return
        if (!inThread)
            typingWatcher.wake()
        posts.catchUp()
    }
    onStatusChanged: {
        if (status !== PageStatus.Active)
            return
        integrations.setChat(channelId, teamId)
        backFromThread()
        if (!canNavigateForward)
            attachInfoPage()
    }

    function startOrJoinCall() {
        if (!inThisCall)
            calls.join(channelId, channelName, channelType)
        calls.showCall()
    }

    PageHeader {
        id: header

        title: page.inThread ? qsTr("Thread") : page.channelName
        description: page.inThread ? page.channelName : page.statusText(page.partnerStatus)
    }

    BackgroundItem {
        id: backButton

        anchors.top: header.bottom
        height: visible ? Math.max(Theme.itemSizeExtraSmall, backLabel.height + 2 * Theme.paddingSmall) : 0
        visible: page.inThread
        onClicked: pageStack.pop()

        HighlightImage {
            id: backIcon

            x: Theme.horizontalPageMargin
            anchors.verticalCenter: parent.verticalCenter
            source: "image://theme/icon-m-back"
            highlighted: backButton.highlighted
            color: Theme.highlightColor
        }

        Label {
            id: backLabel

            anchors {
                left: backIcon.right
                leftMargin: Theme.paddingMedium
                right: parent.right
                rightMargin: Theme.horizontalPageMargin
                verticalCenter: parent.verticalCenter
            }
            text: qsTr("Back to the chat")
            truncationMode: TruncationMode.Fade
            color: Theme.highlightColor
        }
    }

    // A Mattermost Calls call going on in this chat (mockup K1).
    CallBanner {
        id: callBanner

        anchors.top: backButton.bottom
        width: parent.width
        shown: !page.inThread && page.callHere
        text: shown ? calls.bannerText(page.channelId) : ""
        actionText: !page.callable ? "" : page.inThisCall ? qsTr("Show") : qsTr("Join")
        onActionClicked: page.startOrJoinCall()
    }

    SilicaListView {
        id: listView

        // Less than two screens of loaded messages are left above.
        readonly property bool nearOldest: contentY - originY < 2 * height

        anchors {
            top: callBanner.bottom
            left: parent.left
            right: parent.right
            bottom: inputArea.top
        }
        clip: true
        model: page.posts
        // Row 0 is the newest message; it sits at the bottom.
        verticalLayoutDirection: ListView.BottomToTop
        onMovementEnded: {
            page.noteScrolled()
            page.loadOlderIfNear()
        }
        onNearOldestChanged: page.loadOlderIfNear()

        // Above the oldest message.
        footer: Item {
            width: listView.width
            height: page.posts.hasOlder ? Theme.itemSizeMedium : 0

            BusyIndicator {
                anchors.centerIn: parent
                size: BusyIndicatorSize.Small
                running: page.posts.loadingOlder
            }
        }

        PullDownMenu {
            busy: page.posts.busy

            MenuItem {
                text: page.inThisCall ? qsTr("Show the call")
                                      : page.callHere ? qsTr("Join the call") : qsTr("Start a call")
                visible: page.callable
                onClicked: page.startOrJoinCall()
            }
            MenuItem {
                text: qsTr("Refresh")
                onClicked: {
                    page.following = true
                    page.posts.reload()
                }
            }
        }

        delegate: PostDelegate {
            author: model.author
            avatarUrl: model.avatarUrl
            call: model.call && model.call.startAt !== undefined && calls.revision >= 0
                  ? calls.card(page.channelId, model.postId, model.call, model.own, model.author)
                  : null
            authorStatus: model.groupEnd && !model.own && userStatuses.revision >= 0
                          ? userStatuses.track(model.authorId) : ""
            html: model.agent && agentAnswers.revision >= 0
                  ? agentAnswers.show(model.postId, model.html) : model.html
            files: model.files
            messageAttachments: model.messageAttachments || []
            downloads: fileDownloads.states
            createdAt: model.createdAt
            own: model.own
            system: model.system
            dayStart: model.dayStart
            groupStart: model.groupStart
            groupEnd: model.groupEnd
            replyTo: page.inThread ? "" : model.replyTo
            replyCount: page.inThread ? 0 : model.replyCount
            reactions: model.reactions
            priority: model.priority
            edited: model.edited
            saved: savedPosts.revision >= 0 && savedPosts.isSaved(model.postId)
            reminder: model.reminder || null
            loopInState: model.reminder && agentAnswers.revision >= 0
                         ? agentAnswers.loopInState(model.reminder.targetId) : ""
            highlighted: down || model.postId === page.flashPostId
            onClicked: {
                if (!model.system && !model.reminder)
                    page.showMessageMenu({ postId: model.postId, rootId: model.rootId,
                                           author: model.author, snippet: model.snippet,
                                           message: model.message, own: model.own,
                                           files: model.files,
                                           reactions: model.reactions,
                                           replyCount: model.replyCount,
                                           asked: model.asked,
                                           regenerable: model.regenerable,
                                           saved: savedPosts.isSaved(model.postId) })
            }
            onLoopIn: agentAnswers.loopIn(model.reminder.targetId, model.reminder.agent)
            onFileClicked: page.useFile(file)
            onPictureClicked: pageStack.push(Qt.resolvedUrl("ImageViewerPage.qml"), { file: file })
            onThreadClicked: page.openThreadOf({ postId: model.postId, rootId: model.rootId })
            onReactionClicked: page.posts.toggleReaction(model.postId, name)
            onReactionHeld: page.showReactions(model.postId, name)
            onAttachmentAction: page.runAttachmentAction(model.postId, action)
            onAuthorClicked: page.showAuthor(model.authorId)
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !page.posts.busy
            text: page.threadGone ? qsTr("The thread is deleted")
                  : page.posts.errorText.length > 0 ? qsTr("Could not load messages")
                                                    : qsTr("No messages yet")
            hintText: page.threadGone ? ""
                      : page.posts.errorText.length > 0 ? page.posts.errorText
                                                        : qsTr("Write the first message below.")
        }

        VerticalScrollDecorator {}
    }

    PillButton {
        anchors {
            horizontalCenter: listView.horizontalCenter
            bottom: listView.bottom
            bottomMargin: Theme.paddingMedium
        }
        text: qsTr("New messages")
        visible: page.newBelow && !page.posts.excerpt
        onClicked: page.showLatest()
    }

    BusyIndicator {
        anchors.centerIn: listView
        size: BusyIndicatorSize.Large
        running: page.posts.busy && listView.count === 0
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
        visible: !page.threadGone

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
                model: page.uploads
                visible: page.uploads.count > 0
                onRemoveRequested: page.uploads.remove(key)
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: page.notice.length > 0 ? page.notice
                                             : listView.count > 0 ? page.posts.errorText : ""
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                preferredWidth: Theme.buttonWidthLarge
                text: qsTr("Show the latest messages")
                visible: page.posts.excerpt
                onClicked: {
                    page.following = true
                    page.posts.reload()
                }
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
                    onClicked: page.stopReplying()
                }
            }

            // The chosen priority; tap it to change it.
            Item {
                width: parent.width
                height: visible ? clearPriority.height : 0
                visible: page.priority.length > 0

                PriorityLabel {
                    x: Theme.horizontalPageMargin
                    anchors.verticalCenter: parent.verticalCenter
                    priority: page.priority
                }

                MouseArea {
                    anchors.fill: parent
                    enabled: !chatInput.busy
                    onClicked: priorityMenu.open()
                }

                IconButton {
                    id: clearPriority

                    anchors.right: parent.right
                    anchors.rightMargin: Theme.horizontalPageMargin - Theme.paddingMedium
                    icon.source: "image://theme/icon-m-clear"
                    enabled: !chatInput.busy
                    onClicked: draftKeeper.priority = ""
                }
            }

            ChatInput {
                id: chatInput

                width: parent.width
                busy: page.posts.sending || scheduledPosts.sending || commandRunner.busy
                hasAttachments: page.uploads.ready
                attachmentsBusy: page.uploads.uploading
                onSendRequested: page.send(text)
                onLinkRequested: page.askForLink()
                onEmojiRequested: page.askForEmoji()
                onWordChanged: page.suggest()
                onTyped: typingWatcher.sendTyping(page.rootId)
            }

            // The tool row (0.45): what the push-up menu used to hold, one
            // tap away. The buttons share the width; those the server or
            // the settings do not offer are left out.
            Row {
                id: toolRow

                readonly property int shown: 2 + (callTool.visible ? 1 : 0) + (aiTool.visible ? 1 : 0)
                                             + (laterTool.visible ? 1 : 0)
                                             + (priorityTool.visible ? 1 : 0)
                readonly property real toolWidth: width / shown

                x: Theme.paddingMedium
                width: parent.width - 2 * x

                ChatTool {
                    width: toolRow.toolWidth
                    iconName: "attach"
                    text: qsTr("Attach")
                    checked: page.attachOpen
                    onClicked: page.attachOpen = !page.attachOpen
                }

                ChatTool {
                    width: toolRow.toolWidth
                    iconName: "camera"
                    text: qsTr("Camera")
                    onClicked: page.takePhoto()
                }

                ChatTool {
                    id: aiTool

                    width: toolRow.toolWidth
                    iconName: "ai"
                    text: qsTr("AI")
                    visible: agentsModel.count > 0
                    enabled: !chatInput.busy
                    onClicked: {
                        page.attachOpen = false
                        page.askForRewrite()
                    }
                }

                ChatTool {
                    id: laterTool

                    width: toolRow.toolWidth
                    iconName: "clock"
                    text: qsTr("Later")
                    visible: serverFeatures.scheduledMessages
                    enabled: !chatInput.busy
                    onClicked: {
                        page.attachOpen = false
                        page.askForTime()
                    }
                }

                ChatTool {
                    id: priorityTool

                    width: toolRow.toolWidth
                    iconName: "flag"
                    text: qsTr("Important")
                    visible: serverFeatures.messagePriority && page.rootId.length === 0
                    enabled: !chatInput.busy
                    checked: page.priority.length > 0
                    onClicked: {
                        page.attachOpen = false
                        priorityMenu.open()
                    }
                }

                // Starts a call, or joins or shows the one going on (0.52.1:
                // the header's phone button was too close to the back
                // gesture). The rich text editor is turned on in Settings.
                ChatTool {
                    id: callTool

                    width: toolRow.toolWidth
                    iconName: "phone"
                    text: page.inThisCall ? qsTr("Show") : page.callHere ? qsTr("Join") : qsTr("Call")
                    visible: page.callable
                    checked: page.inThisCall
                    onClicked: {
                        page.attachOpen = false
                        page.startOrJoinCall()
                    }
                }
            }

            // The attach panel, opened by Attach in the tool row.
            Grid {
                id: attachPanel

                readonly property int shown: nextcloudTile.visible ? 4 : 3
                readonly property real tileWidth: (width - (columns - 1) * spacing) / columns

                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                columns: shown === 4 ? 2 : 3
                spacing: Theme.paddingMedium
                visible: page.attachOpen

                ChatTool {
                    width: attachPanel.tileWidth
                    tile: true
                    iconName: "camera"
                    text: qsTr("Take a photo or video")
                    onClicked: page.takePhoto()
                }

                ChatTool {
                    width: attachPanel.tileWidth
                    tile: true
                    iconName: "picture"
                    text: qsTr("Pictures and videos")
                    enabled: page.uploads.count < 10
                    onClicked: {
                        page.attachOpen = false
                        pageStack.push(mediaPicker)
                    }
                }

                ChatTool {
                    width: attachPanel.tileWidth
                    tile: true
                    iconName: "file"
                    text: qsTr("File")
                    enabled: page.uploads.count < 10
                    onClicked: {
                        page.attachOpen = false
                        pageStack.push(filePicker)
                    }
                }

                ChatTool {
                    id: nextcloudTile

                    width: attachPanel.tileWidth
                    tile: true
                    iconName: "cloud"
                    text: qsTr("From Nextcloud")
                    visible: settings.nextcloudFiles && nextcloud.loggedIn
                    onClicked: {
                        page.attachOpen = false
                        page.askForNextcloudFile()
                    }
                }
            }

            Item {
                width: parent.width
                height: Theme.paddingSmall
            }
        }

        // What is used now and then. Without any of it there is no menu.
        PushUpMenu {
            busy: page.uploads.uploading
            visible: page.rewritten || (page.summarizable && !page.inThread)
                     || (skills.available && agentsModel.count > 0)

            MenuItem {
                text: qsTr("Run a skill")
                visible: skills.available && agentsModel.count > 0
                enabled: !chatInput.busy
                onClicked: {
                    chatInput.commit()
                    pageStack.push(Qt.resolvedUrl("SkillsPage.qml"),
                                   { target: page, channelId: page.channelId })
                }
            }

            MenuItem {
                text: qsTr("Undo the rewrite")
                visible: page.rewritten
                enabled: !chatInput.busy
                onClicked: page.undoRewrite()
            }

            MenuItem {
                text: qsTr("Summarize")
                visible: page.summarizable && !page.inThread
                onClicked: page.askForSummary()
            }

        }
    }

    // Over the messages, so that they do not move while writing.
    SuggestionList {
        anchors.bottom: inputArea.top
        width: parent.width
        maximumHeight: inputArea.y
        model: page.inUse ? suggestions : null
        onChosen: chatInput.complete(suggestions.pick(index))
    }

    DraftKeeper {
        id: draftKeeper

        store: drafts
        input: chatInput
        files: page.uploads
        channelId: page.channelId
        threadId: page.threadId
        active: page.status === PageStatus.Active
        onThreadRestored: page.showThread(rootId)
    }

    Connections {
        target: page.uploads
        onFailed: page.notice = message
    }

    Connections {
        target: integrations
        onFailed: {
            if (page.status === PageStatus.Active)
                page.notice = message
        }
    }

    Connections {
        target: agentAnswers
        onFailed: {
            if (page.inUse)
                page.notice = message
        }
    }

    Connections {
        target: summaries
        onStarted: {
            if (page.summaryAsked)
                page.openSummary(agentId, channelId, postId)
        }
        onFailed: {
            if (page.summaryAsked)
                page.notice = message
            page.summaryAsked = false
        }
    }

    Connections {
        target: commandRunner
        onOpened: if (page.commandAsked) page.openChat(channelId, name, type, teamId)
        onLinkFound: if (page.commandAsked) Qt.openUrlExternally(url)
        onDone: if (page.commandAsked) page.commandDone(trigger)
        onFailed: {
            if (page.commandAsked)
                page.notice = message
            page.commandAsked = false
        }
    }

    Connections {
        target: scheduledPosts
        onScheduled: {
            if (!page.scheduling)
                return
            page.scheduling = false
            page.startAfresh()
            Notices.show(qsTr("The message is scheduled"), Notice.Short)
        }
        onScheduleFailed: {
            if (!page.scheduling)
                return
            page.scheduling = false
            page.notice = qsTr("Could not schedule the message: %1").arg(message)
        }
    }

    Connections {
        target: fileDownloads
        onSaved: {
            if (!page.threadOpen) // else the thread tells
                Notices.show(qsTr("%1 is in Downloads").arg(name), Notice.Short)
        }
        onFailed: {
            if (!page.threadOpen)
                page.notice = message
        }
    }

    Connections {
        target: settings
        onRichTextEditorChanged: chatInput.setRich(settings.richTextEditor)
    }

    Connections {
        target: cameraLauncher
        onFailed: {
            if (page.awaitingCamera)
                page.notice = message
            page.awaitingCamera = false
        }
        onCapturesFound: {
            if (page.awaitingCamera)
                page.uploads.add(files)
            page.awaitingCamera = false
        }
    }

    // Once the list knows how high the new messages are.
    Timer {
        id: olderTimer

        interval: 100
        onTriggered: page.loadOlderIfNear()
    }

    Timer {
        id: flashTimer

        interval: 2500
        onTriggered: page.flashPostId = ""
    }

    Connections {
        target: page.posts
        onFocusFound: {
            listView.positionViewAtIndex(row, ListView.Center)
            page.flashPostId = page.focusPostId
            flashTimer.restart()
            page.noteScrolled()
        }
        onArrived: {
            page.newBelow = !page.following || listView.moving
            page.unseen = true
            page.markSeen()
        }
        onSent: {
            page.showLatest()
            page.startAfresh()
        }
        onRemoved: {
            page.threadGone = page.threadGone || postId === page.threadId
            if (page.replyTarget && page.replyTarget.rootId === postId)
                page.stopReplying()
        }
        // The messages are there now; a draft may reply to one of them.
        onCountChanged: {
            if (page.following && !listView.moving)
                page.showLatest()
            if (page.replyTarget && page.replyTarget.author.length === 0)
                page.showThread(page.replyTarget.rootId)
            olderTimer.restart()
        }
    }

    // Sailfish OS' own picker: browse pictures and videos (and other
    // content) and pick one or more.
    Component {
        id: mediaPicker

        MultiContentPickerDialog {
            title: qsTr("Send media")
            onAccepted: page.attachSelected(selectedContent)
        }
    }

    // Any file in the folders the app may read (Documents, Downloads,
    // Pictures, Videos), such as an .rpm package.
    Component {
        id: filePicker

        MultiFilePickerDialog {
            title: qsTr("Send file")
            nameFilters: ["*"]
            onAccepted: page.attachSelected(selectedContent)
        }
    }

    ActionSheet {
        id: priorityMenu

        anchors.fill: parent
        title: qsTr("Message priority")
        subtitle: qsTr("Now: %1").arg(page.priorityText(page.priority))
        actions: page.priorities.map(page.priorityText)
        onTriggered: draftKeeper.priority = page.priorities[index]
    }

    // The options of a message attachment's menu.
    ActionSheet {
        id: optionMenu

        anchors.fill: parent
        title: page.attachmentTarget ? page.attachmentTarget.action.name : ""
        actions: page.attachmentTarget
                 ? page.attachmentTarget.action.options.map(function(o) { return o.text })
                 : []
        onTriggered: page.runAttachmentOption(index)
    }

    // The menu of a tapped message.
    ActionSheet {
        id: messageMenu

        anchors.fill: parent
        title: page.menuTarget ? page.menuTarget.author : ""
        subtitle: page.menuTarget ? page.menuTarget.snippet : ""
        actions: page.menuActions.map(page.actionText)
        onTriggered: page.runMessageAction(page.menuActions[index], page.menuTarget)
    }
}
