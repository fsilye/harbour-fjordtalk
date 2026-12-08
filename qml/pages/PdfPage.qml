// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Shows a PDF file from a chat (documentView, pdf/viewer.html): scroll
// through the pages, pinch to zoom. The X in the top right corner closes it.
import QtQuick 2.0
import Sailfish.Silica 1.0
import Sailfish.WebView 1.0
import "../components"

WebViewPage {
    id: page

    property var file: ({}) // as in PostsModel's "files" role
    property int ticket
    readonly property bool ready: documentView.pageUrl.toString().length > 0

    allowedOrientations: Orientation.All
    Component.onCompleted: ticket = documentView.open(file.id, file.name, file.size, file.viewer)
    Component.onDestruction: documentView.close(ticket)

    DocumentHeader {
        id: header

        width: parent.width
        title: page.file.name || ""
        onCloseRequested: pageStack.pop()
    }

    WebView {
        id: webView

        anchors {
            top: header.bottom
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        url: page.ready ? documentView.pageUrl : "about:blank"
        visible: page.ready
    }

    DocumentStatus {
        width: parent.width
        anchors.centerIn: webView
        busy: documentView.busy
        received: documentView.received
        size: page.file.size || 0
        errorText: documentView.errorText
    }
}
