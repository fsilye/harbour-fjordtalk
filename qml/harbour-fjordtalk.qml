// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The page stack follows the active account: the login page when no server
// is logged in; otherwise, from left to right, Unified Unreads (when turned
// on in Settings), the server picker (ServersPage, with several servers)
// and the Teams page.
//
// The stack is only ever rebuilt from homeTimer, never directly from a
// signal: those signals come from taps (switching server, a settings
// switch), and destroying the tapped page inside its own handler breaks.
//
// The cover's open button can lead somewhere (CoverPage): Unified Unreads
// (showUnreadsFromCover) or a mention (openChat with a message to show).
// The stack is then rebuilt to the home pages with that on top. So can a
// tapped notification (notifications), which may also have started the app.
//
// While the app lock is locked (appLock), LockPage lies on top and the stack
// is not rebuilt; a rebuild asked for meanwhile waits until it is unlocked.
//
// An integration's dialog (integrations: a poll's) opens on top of what is
// shown (InteractiveDialogPage), once the page stack is at rest; a newer
// one replaces it.
//
// A Mattermost call (0.49) runs in CallEngine, here in the window, so it
// goes on whatever page is shown; CallBar, the green line on top, leads
// back to CallPage from any other page (mockup K4).
//
// A call that rings (calls.incoming, 0.50) plays the ringtone (Ringer, for
// 30 seconds as Mattermost Mobile, not with Do Not Disturb or Out of
// office) and shows IncomingCallPage when FjordTalk is in front, or a
// notification with Answer and Decline (CallNotification) when it is not.
import QtQuick 2.0
import Sailfish.Silica 1.0
import Nemo.KeepAlive 1.2
import "pages"
import "cover"
import "components"
import "call"
import FjordTalk 1.0

ApplicationWindow {
    id: app

    // A chat to open once the stack has been rebuilt for its server:
    // { channelId, name, type, focusPostId, focusAt }.
    property var pendingChat: null
    // Its server, when it was asked for before the session was restored.
    property string pendingAccountId
    property bool restored
    // Show Unified Unreads once the stack has been rebuilt.
    property bool pendingUnreads
    // Settings changed the pages; rebuild when the user leaves Settings.
    property bool homeOutdated
    // homeTimer fired while locked.
    property bool homeWaiting

    function homePages() {
        var pages = []
        if (settings.unifiedUnreads)
            pages.push("pages/UnifiedUnreadsPage.qml")
        if (accounts.loggedInCount > 1)
            pages.push("pages/ServersPage.qml")
        pages.push("pages/TeamsPage.qml")
        return pages
    }

    // All but the last page are put in place at once; the last one slides
    // in when animated.
    function showPages(pages, animated) {
        var last = animated ? PageStackAction.Animated : PageStackAction.Immediate
        pageStack.replaceAbove(null, Qt.resolvedUrl(pages[0]), {},
                               pages.length > 1 ? PageStackAction.Immediate : last)
        for (var i = 1; i < pages.length; ++i)
            pageStack.push(Qt.resolvedUrl(pages[i]), {},
                           i < pages.length - 1 ? PageStackAction.Immediate : last)
    }

    function showHome(animated) {
        pageStack.completeAnimation()
        if (session.loggedIn)
            showPages(homePages(), animated)
        else
            pageStack.replaceAbove(null, Qt.resolvedUrl("pages/LoginPage.qml"))
    }

    function pushChat(chat) {
        pageStack.completeAnimation()
        channelsModel.markViewed(chat.channelId)
        pageStack.push(Qt.resolvedUrl("pages/ChatPage.qml"),
                       { channelId: chat.channelId, channelName: chat.name,
                         channelType: chat.type, focusPostId: chat.focusPostId || "",
                         focusAt: chat.focusAt || 0 })
    }

    // From Unified Unreads: the chat on the chat's server.
    function openChat(accountId, channelId, name, type) {
        var chat = { channelId: channelId, name: name, type: type }
        if (accountId === accounts.activeId) {
            pushChat(chat)
            return
        }
        pendingChat = chat
        session.switchTo(accountId) // accountChanged -> homeTimer -> pushChat
    }

    // From the cover or a notification: the chat with the message in view, on top of the home
    // pages of the message's server.
    function openMessage(accountId, channelId, name, type, postId, postAt) {
        pendingChat = { channelId: channelId, name: name, type: type,
                        focusPostId: postId, focusAt: postAt }
        if (restored)
            rebuildFor(accountId)
        else
            pendingAccountId = accountId
    }

    function restoreSession() {
        session.restore()
        restored = true
        if (pendingAccountId.length > 0)
            rebuildFor(pendingAccountId)
        pendingAccountId = ""
    }

    function showUnreadsFromCover() {
        pendingUnreads = true
        rebuildFor(accounts.activeId)
    }

    function rebuildFor(accountId) {
        if (accountId !== accounts.activeId) {
            session.switchTo(accountId) // accountChanged -> homeTimer
            return
        }
        homeTimer.animated = false
        homeTimer.restart()
    }

    // Unified Unreads is the first home page when turned on in Settings;
    // otherwise it goes on top.
    function showUnreads() {
        if (!settings.unifiedUnreads) {
            pageStack.push(Qt.resolvedUrl("pages/UnifiedUnreadsPage.qml"), {},
                           PageStackAction.Immediate)
            return
        }
        var first = pageStack.find(function(page) {
            return page.objectName === "unifiedUnreadsPage"
        })
        if (first)
            pageStack.pop(first, PageStackAction.Immediate)
    }

    function showLock() {
        pageStack.completeAnimation()
        pageStack.push(Qt.resolvedUrl("pages/LockPage.qml"), {}, PageStackAction.Immediate)
    }

    // A rebuild that waited replaces LockPage too.
    function hideLock() {
        pageStack.completeAnimation()
        if (homeWaiting)
            homeTimer.restart()
        else if (pageStack.currentPage && pageStack.currentPage.objectName === "lockPage")
            pageStack.pop(undefined, PageStackAction.Immediate)
        homeWaiting = false
    }

    function showDialog() {
        if (pageStack.busy) {
            dialogTimer.restart()
            return
        }
        var url = Qt.resolvedUrl("pages/InteractiveDialogPage.qml")
        if (pageStack.currentPage && pageStack.currentPage.objectName === "integrationDialog")
            pageStack.replace(url)
        else
            pageStack.push(url)
    }

    function inSettings() {
        return pageStack.currentPage && pageStack.currentPage.objectName === "settingsPage"
    }

    initialPage: Component { LoginPage {} }
    // Something rings, or stopped ringing.
    function followIncoming() {
        var call = calls.incoming
        if (call.channelId === undefined) {
            ringer.stop()
            ringTimer.stop()
            callNotification.close()
            var top = pageStack.currentPage
            if (top && top.objectName === "incomingCallPage" && !pageStack.busy)
                pageStack.pop()
            return
        }
        if (myProfile.status !== "dnd" && myProfile.status !== "ooo") {
            ringer.start()
            ringTimer.restart()
        }
        if (Qt.application.active)
            showIncoming()
        else
            callNotification.show(call.channelId, call.callerName,
                                  call.channelType === "G"
                                  ? qsTr("is calling %1").arg(call.channelName)
                                  : qsTr("is calling you"))
    }

    function showIncoming() {
        if (calls.incoming.channelId === undefined)
            return
        var top = pageStack.currentPage
        if (top && top.objectName === "incomingCallPage")
            return
        if (pageStack.busy) {
            incomingTimer.restart()
            return
        }
        callNotification.close()
        var page = pageStack.push(Qt.resolvedUrl("pages/IncomingCallPage.qml"))
        page.messageRequested.connect(function(channelId, name, type) {
            app.openChat(accounts.activeId, channelId, name, type)
        })
    }

    function showCall() {
        if (pageStack.currentPage && pageStack.currentPage.objectName === "callPage")
            return
        if (pageStack.busy) {
            callTimer.restart()
            return
        }
        pageStack.push(Qt.resolvedUrl("pages/CallPage.qml"))
    }

    cover: Component {
        CoverPage {
            onActivationRequested: app.activate()
            onUnreadsRequested: app.showUnreadsFromCover()
        }
    }
    allowedOrientations: defaultAllowedOrientations
    // After the window is complete, so the page stack can be changed.
    Component.onCompleted: {
        emojiModel.setInlineSize(Math.round(Theme.fontSizeMedium * 1.2))
        if (appLock.locked)
            showLock()
        restoreTimer.start()
    }

    CallEngine {
        id: callEngine

        anchors.fill: parent
        // Its web view shows the call's video over the call page (0.52);
        // the engine takes no taps itself. Below CallBar (z 50).
        z: 40
    }

    Connections {
        target: calls
        // After an answer, followIncoming() has taken IncomingCallPage away.
        onShowRequested: app.showCall()
        onIncomingChanged: app.followIncoming()
    }

    Ringer {
        id: ringer
    }

    // As Mattermost Mobile: 30 seconds of ringing; the call stays shown.
    Timer {
        id: ringTimer

        interval: 30 * 1000
        onTriggered: ringer.stop()
    }

    Timer {
        id: incomingTimer

        interval: 300
        onTriggered: app.showIncoming()
    }

    CallNotification {
        id: callNotification

        service: "io.github.fsilye.harbour-fjordtalk" // UrlHandler
        path: "/"
        iface: "io.github.fsilye.fjordtalk"
        showMethod: "showCall"
        answerMethod: "answerCall"
        declineMethod: "declineCall"
    }

    // Tapping the notification.
    Connections {
        target: urlHandler
        onShowCallRequested: {
            app.activate()
            app.showIncoming()
        }
        onAnswerCallRequested: app.activate()
    }

    Timer {
        id: callTimer

        interval: 300
        onTriggered: app.showCall()
    }

    CallBar {
        readonly property var call: calls.current

        width: parent.width
        z: 50
        shown: call.active === true && !(pageStack.currentPage
                                          && pageStack.currentPage.objectName === "callPage")
        text: call.inCall === true ? qsTr("In a call · %1 · tap to go back").arg(clock(call.seconds))
                                   : qsTr("Joining the call · tap to go back")
        onClicked: app.showCall()

        function clock(s) {
            s = s || 0
            var m = Math.floor(s / 60)
            var r = s % 60
            return m + ":" + (r < 10 ? "0" : "") + r
        }
    }

    Timer {
        id: restoreTimer

        interval: 0
        onTriggered: app.restoreSession()
    }

    Timer {
        id: homeTimer

        property bool animated: true

        interval: 0
        onTriggered: {
            if (appLock.locked) {
                app.homeWaiting = true
                return
            }
            app.showHome(animated)
            animated = true
            if (session.loggedIn && app.pendingChat)
                app.pushChat(app.pendingChat)
            else if (session.loggedIn && app.pendingUnreads)
                app.showUnreads()
            app.pendingChat = null
            app.pendingUnreads = false
        }
    }

    Connections {
        target: session
        onAccountChanged: homeTimer.restart()
    }

    Timer {
        id: dialogTimer

        interval: 100
        onTriggered: app.showDialog()
    }

    Connections {
        target: integrations
        onDialogOpened: app.showDialog()
    }

    Connections {
        target: unifiedUnreads
        onOpenRequested: app.openChat(accountId, channelId, name, type)
    }

    Connections {
        target: latestMention
        onOpenRequested: app.openMessage(accountId, channelId, name, type, postId, postAt)
    }

    Connections {
        target: latestAllMention
        onOpenRequested: app.openMessage(accountId, channelId, name, type, postId, postAt)
    }

    Connections {
        target: latestKeywordMention
        onOpenRequested: app.openMessage(accountId, channelId, name, type, postId, postAt)
    }

    Connections {
        target: notifications
        onPublished: systemNotifications.publish(notification, quiet)
        onWithdrawn: systemNotifications.withdraw(key)
        onOpenRequested: {
            app.activate()
            app.openMessage(accountId, channelId, name, type, postId, postAt)
        }
    }

    SystemNotifications {
        id: systemNotifications

        service: "io.github.fsilye.harbour-fjordtalk" // UrlHandler
        path: "/"
        iface: "io.github.fsilye.fjordtalk"
        method: "openMessage"
        onDismissed: notifications.forget(key)
    }

    Binding {
        target: notifications
        property: "shownChannelId"
        value: pageStack.currentPage ? pageStack.currentPage.shownChannelId || "" : ""
    }

    // What was missed while the phone slept or had no connection.
    StatusCheck {
        active: settings.notifications && session.loggedIn
        checker: notifications
    }

    Connections {
        target: Qt.application
        onActiveChanged: {
            appLock.setActive(Qt.application.active)
            if (Qt.application.active)
                app.showIncoming()
            if (Qt.application.active)
                notifications.check()
        }
    }

    Connections {
        target: appLock
        onLockedChanged: {
            if (appLock.locked)
                app.showLock()
            else
                app.hideLock()
        }
    }

    KeepAlive {
        enabled: notifications.busy
    }

    // From the message menu; the user may have left the chat meanwhile.
    Connections {
        target: postsModel
        onActionFailed: Notices.show(message, Notice.Long)
        onMarkedUnread: Notices.show(qsTr("Marked as unread"), Notice.Short)
    }

    Connections {
        target: threadPosts
        onActionFailed: Notices.show(message, Notice.Long)
        onMarkedUnread: Notices.show(qsTr("Marked as unread"), Notice.Short)
    }

    Connections {
        target: savedPosts
        onFailed: Notices.show(message, Notice.Long)
    }

    Connections {
        target: settings
        onUnifiedUnreadsChanged: app.homeOutdated = session.loggedIn
    }

    // Back from Settings: put Unified Unreads in or out of the stack.
    Connections {
        target: pageStack
        onBusyChanged: {
            if (pageStack.busy || !app.homeOutdated || app.inSettings())
                return
            app.homeOutdated = false
            homeTimer.animated = false
            homeTimer.restart()
        }
    }

    // Status from Nextcloud.
    StatusCheck {
        active: settings.nextcloudStatus && nextcloud.loggedIn && session.loggedIn
        checker: nextcloudStatus
    }

    // In a meeting from the Nextcloud calendar.
    StatusCheck {
        active: settings.meetingStatus && nextcloud.loggedIn && session.loggedIn
        checker: meetingStatus
    }

    // The login to Nextcloud was completed in the web browser: come back.
    Connections {
        target: nextcloud
        onLoginFinished: app.activate()
    }

    // The web browser handed back an SSO login: come to the front.
    Connections {
        target: urlHandler
        onUrlReceived: app.activate()
    }
}
