// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

import QtQuick 2.0
import Sailfish.Silica 1.0
import "pages"

ApplicationWindow {
    id: app

    initialPage: Component { LoginPage {} }
    cover: Qt.resolvedUrl("cover/CoverPage.qml")
    allowedOrientations: defaultAllowedOrientations
    Component.onCompleted: session.restore()

    Connections {
        target: session
        onLoggedInChanged: pageStack.replaceAbove(null, session.loggedIn
                                                  ? Qt.resolvedUrl("pages/TeamsPage.qml")
                                                  : Qt.resolvedUrl("pages/LoginPage.qml"))
    }

    // The web browser handed back an SSO login: come to the front.
    Connections {
        target: urlHandler
        onUrlReceived: app.activate()
    }
}
