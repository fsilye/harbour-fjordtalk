// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Shows the server's SSO (OAuth 2.0 / SAML) login page and watches for the
// redirect to mmauth://callback that carries the login code or token.
import QtQuick 2.0
import Sailfish.Silica 1.0
import Sailfish.WebView 1.0

WebViewPage {
    id: page

    property string providerId
    property string providerLabel
    property bool handled

    function handleUrl(address) {
        if (handled || !session.isSsoCallback(address))
            return
        handled = true
        session.completeSso(address)
        pageStack.pop()
    }

    allowedOrientations: Orientation.All

    WebView {
        anchors.fill: parent
        url: session.ssoLoginUrl(page.providerId)
        onUrlChanged: page.handleUrl(url.toString())
        onLoadingChanged: page.handleUrl(url.toString())
    }
}
