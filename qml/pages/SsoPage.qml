// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Shows the server's SSO (OAuth 2.0 / SAML) login page and watches for the
// redirect to mmauth://callback that carries the login code or token.
//
// The Sailfish WebView (Gecko ESR 153, Sailfish OS 5.3) does not always
// report a move to an unknown scheme such as mmauth:// in its url (0.51.1
// on the phone: the login finished and no answer came). So the answer is
// looked for three ways:
// - the web view's url, also Gecko's error page for an unknown protocol
//   (about:neterror?...&u=mmauth%3A...);
// - after each page: a script finds an mmauth://callback link, refresh or
//   address in the page and puts it in document.title ("fjordtalk-sso ...");
//   runJavaScript results come back empty on the phone, the title does not
//   (as calls/call.js);
// - the button at the bottom moves the login to the Sailfish OS web browser
//   (BrowserLoginPage), which hands mmauth:// to FjordTalk.
import QtQuick 2.0
import Sailfish.Silica 1.0
import Sailfish.WebView 1.0

WebViewPage {
    id: page

    property string providerId
    property string providerLabel
    property bool handled

    readonly property string titlePrefix: "fjordtalk-sso "
    // Looks in the page for the mmauth://callback address and puts it in
    // the title. It never sends anything anywhere.
    readonly property string findAnswer:
        "(function(){var f='';try{" +
        "var a=document.querySelector('a[href^=\"mmauth:\"]');if(a)f=a.getAttribute('href');" +
        "if(!f){var m=document.querySelector('meta[http-equiv=\"refresh\" i]');" +
        "if(m){var c=m.getAttribute('content')||'';var i=c.toLowerCase().indexOf('mmauth:');" +
        "if(i>=0)f=c.substring(i).replace(/['\"]/g,'');}}" +
        "if(!f){var h=document.documentElement?document.documentElement.innerHTML:'';" +
        "var r=/mmauth:\\/\\/callback[^\"'<>\\s\\\\]*/.exec(h);if(r)f=r[0].replace(/&amp;/g,'&');}" +
        "}catch(e){}" +
        "if(f)document.title='" + titlePrefix + "'+f;})()"

    // Gecko's page for a protocol it cannot open names the address in u=.
    function fromErrorPage(address) {
        if (address.indexOf("about:") !== 0)
            return address
        var at = address.indexOf("u=")
        if (at < 0)
            return address
        try {
            return decodeURIComponent(address.substring(at + 2).split("&")[0])
        } catch (e) {
            return address
        }
    }

    function handleUrl(address) {
        address = fromErrorPage(address)
        if (handled || !session.isSsoCallback(address))
            return
        handled = true
        console.warn("sso: the web view gave the answer")
        session.completeSso(address)
        pageStack.pop()
    }

    function useBrowser() {
        handled = true
        console.warn("sso: moved to the web browser")
        pageStack.replace(Qt.resolvedUrl("BrowserLoginPage.qml"),
                          { providerId: page.providerId, providerLabel: page.providerLabel })
    }

    allowedOrientations: Orientation.All

    // Started once: each ssoLoginUrl() makes a new PKCE challenge.
    Component.onCompleted: webView.url = session.ssoLoginUrl(page.providerId)

    WebView {
        id: webView

        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
            bottom: browserBar.top
        }
        onUrlChanged: page.handleUrl(url.toString())
        onLoadingChanged: {
            page.handleUrl(url.toString())
            if (!loading && !page.handled)
                runJavaScript(page.findAnswer)
        }
        onTitleChanged: {
            if (title.indexOf(page.titlePrefix) === 0)
                page.handleUrl(title.substring(page.titlePrefix.length))
        }
    }

    Rectangle {
        id: browserBar

        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        height: browserButton.height + 2 * Theme.paddingMedium
        color: Theme.overlayBackgroundColor

        Button {
            id: browserButton

            anchors.centerIn: parent
            preferredWidth: Theme.buttonWidthLarge
            text: qsTr("Use the web browser instead")
            onClicked: page.useBrowser()
        }
    }
}
