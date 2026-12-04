// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The page stack follows the active account: the login page when no server
// is logged in, the Teams page with one, and with several the server picker
// (ServersPage) to the left of the Teams page.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "pages"

ApplicationWindow {
    id: app

    function showTeams() {
        pageStack.replaceAbove(null, Qt.resolvedUrl("pages/TeamsPage.qml"))
    }

    function showServersAndTeams() {
        pageStack.replaceAbove(null, Qt.resolvedUrl("pages/ServersPage.qml"), {},
                               PageStackAction.Immediate)
        pageStack.push(Qt.resolvedUrl("pages/TeamsPage.qml"))
    }

    function showHome() {
        pageStack.completeAnimation()
        if (!session.loggedIn)
            pageStack.replaceAbove(null, Qt.resolvedUrl("pages/LoginPage.qml"))
        else if (accounts.loggedInCount > 1)
            showServersAndTeams()
        else
            showTeams()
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

    // The web browser handed back an SSO login: come to the front.
    Connections {
        target: urlHandler
        onUrlReceived: app.activate()
    }
}
