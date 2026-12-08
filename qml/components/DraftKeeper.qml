// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    DraftKeeper - keeps what is written in a ChatInput as a draft: puts a
    saved draft into the input when the chat opens, saves changes while the
    user writes and when they leave, and shows changes made on other
    devices - never over something not saved yet. Invisible.

    Properties:
        store (object)     - the drafts, such as DraftSync.
        input (ChatInput)  - where the message is written.
        files (object)     - the message's files, such as AttachmentQueue.
        channelId (string) - the chat.
        threadId (string)  - only write in this thread; empty: in the chat, and in
                             threads with writeIn().
        active (bool)      - the chat is on screen; turning it off saves.
        priority (string)  - the message's priority, kept with the draft (not
                             in a thread, which has none). Set it when the
                             user chooses one; a draft shown sets it too.
        rootId (string, read-only) - the thread written in, or empty.

    Signals:
        threadRestored(string rootId) - a draft was put into the input; it
                                        belongs to this thread (or none).

    Functions:
        start()        - call it once, when the chat opens.
        writeIn(root)  - the user replies in a thread, or no longer (""). Its
                         own draft comes up; without one the text moves there.
        leaveThread(root) - call it before the thread opens on a page of its own:
                         a draft for it is saved and moves there.
        messageSent()  - call it after the input has been cleared.

    Example:
        DraftKeeper {
            store: drafts
            input: chatInput
            files: attachments
            channelId: page.channelId
            active: page.status === PageStatus.Active
        }
*/
import QtQuick 2.0

Item {
    id: root

    property var store
    property var input
    property var files
    property string channelId
    property string threadId
    property bool active
    property string priority
    readonly property string rootId: own.rootId
    readonly property bool inUse: active && Qt.application.active

    signal threadRestored(string rootId)

    function start() {
        show(threadId.length > 0 ? store.find(channelId, threadId) : store.latest(channelId))
        store.open(channelId)
        own.started = true
    }

    function show(draft) {
        own.showing = true
        own.rootId = draft.rootId
        input.setText(draft.text)
        files.restore(draft.files)
        priority = draft.priority
        own.known = signature(draft)
        own.edited = false
        own.showing = false
        threadRestored(draft.rootId)
    }

    // Tells whether a draft is the one in the input.
    function signature(draft) {
        if (draft.text.length === 0)
            return ""
        return JSON.stringify([draft.text, draft.files.map(function(file) { return file.id }),
                               draft.priority])
    }

    function noteEdit() {
        if (own.showing || !own.started)
            return
        own.edited = true
        own.touched = true
        if (!inUse)
            saveNow()
        else if (!saveTimer.running)
            saveTimer.start()
    }

    // The user leaves, or the keyboard handed over the last word after that.
    function saveNow() {
        save()
        store.flush()
    }

    function save() {
        saveTimer.stop()
        if (!own.edited)
            return
        own.edited = false
        var draft = { text: input.content(), files: files.files(),
                      priority: own.rootId.length > 0 ? "" : priority }
        own.known = signature(draft)
        store.edit(channelId, own.rootId, draft.text, draft.files, draft.priority)
    }

    function writeIn(newRootId) {
        if (newRootId === own.rootId)
            return
        input.commit()
        save()
        var draft = store.find(channelId, newRootId)
        if (draft.text.length > 0) {
            show(draft)
            return
        }
        var oldRootId = own.rootId
        own.rootId = newRootId
        noteEdit()
        save()
        store.edit(channelId, oldRootId, "", [], "")
    }

    function leaveThread(threadRootId) {
        input.commit()
        saveNow()
        own.touched = true
        if (own.rootId === threadRootId && !hasUnsavedFiles())
            show(store.find(channelId, ""))
    }

    function messageSent() {
        saveTimer.stop()
        own.edited = false
        own.touched = true
        show(store.find(channelId, threadId))
    }

    // Until the user writes something, the latest draft of the chat is shown.
    function follow() {
        if (own.edited || input.busy || input.composing || hasUnsavedFiles())
            return
        var draft = own.touched || own.known.length > 0 || threadId.length > 0
                    ? store.find(channelId, own.rootId)
                    : store.latest(channelId)
        if (signature(draft) !== own.known)
            show(draft)
    }

    // Files on their way up, or without a text: no draft has them.
    function hasUnsavedFiles() {
        return files.uploading || (files.count > 0 && own.known.length === 0)
    }

    onPriorityChanged: noteEdit()

    // Back in front: what was written on another device meanwhile.
    onInUseChanged: {
        if (!own.started)
            return
        if (inUse) {
            store.open(channelId)
        } else {
            input.commit()
            saveNow()
        }
    }

    QtObject {
        id: own

        property string rootId
        property string known   // signature() as last shown or saved
        property bool started
        property bool showing   // changes are ours, not the user's
        property bool edited    // not saved yet
        property bool touched   // the user has written in this chat
    }

    Timer {
        id: saveTimer

        interval: 1000
        onTriggered: root.save()
    }

    Connections {
        target: root.input
        onEdited: root.noteEdit()
        onComposingChanged: root.noteEdit()
    }

    // Files are uploaded one by one; each finished one belongs to the draft.
    Connections {
        target: root.files
        onStateChanged: root.noteEdit()
    }

    Connections {
        target: root.store
        onChanged: {
            if (own.started && channelId === root.channelId)
                root.follow()
        }
    }
}
