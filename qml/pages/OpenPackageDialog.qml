// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Asks before a package (.rpm, .apk) from a chat is opened, as Sailfish OS
// then offers to install it.
import QtQuick 2.0
import Sailfish.Silica 1.0

Dialog {
    id: dialog

    property string fileName

    allowedOrientations: Orientation.All

    Column {
        width: parent.width
        spacing: Theme.paddingLarge

        DialogHeader {
            acceptText: qsTr("Open")
            title: qsTr("Open the package?")
        }

        Label {
            x: Theme.horizontalPageMargin
            width: parent.width - 2 * Theme.horizontalPageMargin
            text: dialog.fileName
            textFormat: Text.PlainText
            wrapMode: Text.WrapAnywhere
            color: Theme.highlightColor
        }

        Label {
            x: Theme.horizontalPageMargin
            width: parent.width - 2 * Theme.horizontalPageMargin
            text: qsTr("Only install packages from someone you trust.")
            wrapMode: Text.Wrap
            color: Theme.primaryColor
        }
    }
}
