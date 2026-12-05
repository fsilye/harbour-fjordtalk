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
import QtQuick 2.0
import Sailfish.Silica 1.0
import "pages"

ApplicationWindow {
    id: app

    // A chat to open once the stack has been rebuilt for its server.
    property var pendingChat: null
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
                         channelType: chat.type })
    }

    // From Unified Unreads: chat on the chat's server.
    function openChat(accountId, channelId, name, type) {
        var chat = { channelId: channelId, name: name, type: type }
        if (accountId === accounts.activeId) {
            pushChat(chat)
            return
        }
        pendingChat = chat
        session.switchTo(accountId) // accountChanged -> homeTimer -> pushChat
    }

    function inSettings() {
        return pageStack.currentPage && pageStack.currentPage.objectName === "settingsPage"
    }

    initialPage: Component { LoginPage {} }
    cover: Qt.resolvedUrl("cover/CoverPage.qml")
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
            if (app.pendingChat)
                app.pushChat(app.pendingChat)
            app.pendingChat = null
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

    // The web browser handed back an SSO login: come to the front.
    Connections {
        target: urlHandler
        onUrlReceived: app.activate()
    }
}
