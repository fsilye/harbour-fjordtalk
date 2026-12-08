// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Shows a Markdown file from a chat (documentView). Links open in the web
// browser; the X in the top right corner closes it.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property var file: ({}) // as in PostsModel's "files" role
    property int ticket

    allowedOrientations: Orientation.All
    Component.onCompleted: ticket = documentView.open(file.id, file.name, file.size, file.viewer)
    Component.onDestruction: documentView.close(ticket)

    DocumentHeader {
        id: header

        width: parent.width
        title: page.file.name || ""
        onCloseRequested: pageStack.pop()
    }

    SilicaListView {
        id: listView

        anchors {
            top: header.bottom
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        clip: true
        model: documentView.blocks

        delegate: DocumentBlock {
            width: listView.width
            block: modelData
            onLinkActivated: Qt.openUrlExternally(link)
        }

        VerticalScrollDecorator {}
    }

    DocumentStatus {
        width: parent.width
        anchors.centerIn: listView
        busy: documentView.busy
        received: documentView.received
        size: page.file.size || 0
        errorText: documentView.errorText
    }
}
