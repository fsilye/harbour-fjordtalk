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
// The stack is then rebuilt to the home pages with that on top.
import QtQuick 2.0
import Sailfish.Silica 1.0
import Nemo.KeepAlive 1.2
import "pages"
import "cover"

ApplicationWindow {
    id: app

    // A chat to open once the stack has been rebuilt for its server:
    // { channelId, name, type, focusPostId, focusAt }.
    property var pendingChat: null
    // Show Unified Unreads once the stack has been rebuilt.
    property bool pendingUnreads
    // Settings changed the pages; rebuild when the user leaves Settings.
    property bool homeOutdated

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

    // From the cover: the chat with the message in view, on top of the home
    // pages of the message's server.
    function openMessage(accountId, channelId, name, type, postId, postAt) {
        pendingChat = { channelId: channelId, name: name, type: type,
                        focusPostId: postId, focusAt: postAt }
        rebuildFor(accountId)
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

    function inSettings() {
        return pageStack.currentPage && pageStack.currentPage.objectName === "settingsPage"
    }

    initialPage: Component { LoginPage {} }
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
        restoreTimer.start()
    }

    Timer {
        id: restoreTimer

        interval: 0
        onTriggered: session.restore()
    }

    Timer {
        id: homeTimer

        property bool animated: true

        interval: 0
        onTriggered: {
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

    // Custom status by location: every 5 minutes, also while the phone
    // sleeps, the position is checked (geoFence → customStatus, main.cpp).
    BackgroundJob {
        id: geoJob

        enabled: settings.geoStatus && session.loggedIn
        triggeredOnEnable: true
        frequency: BackgroundJob.FiveMinutes
        onTriggered: geoFence.check()
    }

    Connections {
        target: geoFence
        onFinished: {
            if (geoJob.running)
                geoJob.finished()
        }
    }

    // Status from Nextcloud: likewise every 5 minutes (nextcloudStatus).
    BackgroundJob {
        id: nextcloudJob

        enabled: settings.nextcloudStatus && nextcloud.loggedIn && session.loggedIn
        triggeredOnEnable: true
        frequency: BackgroundJob.FiveMinutes
        onTriggered: nextcloudStatus.check()
    }

    Connections {
        target: nextcloudStatus
        onFinished: {
            if (nextcloudJob.running)
                nextcloudJob.finished()
        }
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
