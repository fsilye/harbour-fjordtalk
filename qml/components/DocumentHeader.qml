// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    DocumentHeader - the top of a page that shows a document: its name, and an
    X in the top right corner to close it.

    Properties:
        title (string) - the document's name.

    Signals:
        closeRequested()

    Example:
        DocumentHeader {
            width: parent.width
            title: "report.pdf"
            onCloseRequested: pageStack.pop()
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Item {
    id: root

    property string title

    signal closeRequested()

    height: Math.max(Theme.itemSizeMedium, titleLabel.height + 2 * Theme.paddingSmall)

    Label {
        id: titleLabel

        anchors {
            left: parent.left
            leftMargin: Theme.horizontalPageMargin + Theme.paddingLarge
            right: closeButton.left
            rightMargin: Theme.paddingMedium
            verticalCenter: parent.verticalCenter
        }
        text: root.title
        textFormat: Text.PlainText
        wrapMode: Text.WrapAnywhere
        maximumLineCount: 2
        elide: Text.ElideMiddle
        color: Theme.highlightColor
    }

    IconButton {
        id: closeButton

        anchors {
            right: parent.right
            rightMargin: Theme.horizontalPageMargin - Theme.paddingMedium
            verticalCenter: parent.verticalCenter
        }
        icon.source: "image://theme/icon-m-close"
        onClicked: root.closeRequested()
    }
}
