// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The page stack follows the active account: the login page when no server
// is logged in; otherwise, from left to right, Unified Unreads (when turned
// on in Settings), the server picker (ServersPage, with several servers)
// and the Teams page.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "pages"

ApplicationWindow {
    id: app

    function homePages() {
        var pages = []
        if (settings.unifiedUnreads)
            pages.push("pages/UnifiedUnreadsPage.qml")
        if (accounts.loggedInCount > 1)
            pages.push("pages/ServersPage.qml")
        pages.push("pages/TeamsPage.qml")
        return pages
    }

    // All but the last page are put in place at once; the last one slides in.
    function showPages(pages) {
        pageStack.replaceAbove(null, Qt.resolvedUrl(pages[0]), {},
                               pages.length > 1 ? PageStackAction.Immediate
                                                : PageStackAction.Animated)
        for (var i = 1; i < pages.length; ++i)
            pageStack.push(Qt.resolvedUrl(pages[i]), {},
                           i < pages.length - 1 ? PageStackAction.Immediate
                                                : PageStackAction.Animated)
    }

    function showHome() {
        pageStack.completeAnimation()
        if (session.loggedIn)
            showPages(homePages())
        else
            pageStack.replaceAbove(null, Qt.resolvedUrl("pages/LoginPage.qml"))
    }

    // From Unified Unreads: chat on the chat's server.
    function openChat(accountId, channelId, name, type) {
        if (accountId !== accounts.activeId)
            session.switchTo(accountId) // rebuilds the stack (showHome)
        pageStack.completeAnimation()
        channelsModel.markViewed(channelId)
        pageStack.push(Qt.resolvedUrl("pages/ChatPage.qml"),
                       { channelId: channelId, channelName: name, channelType: type })
    }

    initialPage: Component { LoginPage {} }
    cover: Qt.resolvedUrl("cover/CoverPage.qml")
    allowedOrientations: defaultAllowedOrientations
    // After the window is complete, so the page stack can be changed.
    Component.onCompleted: restoreTimer.start()

    Timer {
        id: restoreTimer

        interval: 0
        onTriggered: session.restore()
    }

    Connections {
        target: session
        onAccountChanged: app.showHome()
    }

    Connections {
        target: unifiedUnreads
        onOpenRequested: app.openChat(accountId, channelId, name, type)
    }

    // Turning Unified Unreads on or off changes the pages; stay in Settings.
    Connections {
        target: settings
        onUnifiedUnreadsChanged: {
            if (!session.loggedIn)
                return
            app.showHome()
            pageStack.completeAnimation()
            pageStack.push(Qt.resolvedUrl("pages/SettingsPage.qml"), {},
                           PageStackAction.Immediate)
        }
    }

    // The web browser handed back an SSO login: come to the front.
    Connections {
        target: urlHandler
        onUrlReceived: app.activate()
    }
}
