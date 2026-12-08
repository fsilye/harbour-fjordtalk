// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    DocumentStatus - in place of a document that is still being fetched, or
    that cannot be shown: a busy indicator with the progress, or why.

    Properties:
        busy (bool)        - it is being fetched.
        received (real)    - how much of it has come, in bytes.
        size (real)        - its size in bytes; 0 when unknown.
        errorText (string) - why it cannot be shown; empty when it can.

    Example:
        DocumentStatus {
            width: parent.width
            anchors.centerIn: parent
            busy: true
            received: 1000
            size: 5000
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Column {
    id: root

    property bool busy
    property real received
    property real size
    property string errorText

    spacing: Theme.paddingLarge
    visible: busy || errorText.length > 0

    BusyIndicator {
        anchors.horizontalCenter: parent.horizontalCenter
        size: BusyIndicatorSize.Large
        running: root.busy
        visible: root.busy
    }

    Label {
        x: Theme.horizontalPageMargin
        width: parent.width - 2 * Theme.horizontalPageMargin
        text: root.size > 0 ? Math.min(100, Math.floor(100 * root.received / root.size)) + " %"
                            : Format.formatFileSize(root.received)
        horizontalAlignment: Text.AlignHCenter
        color: Theme.secondaryHighlightColor
        visible: root.busy
    }

    ErrorLabel {
        x: Theme.horizontalPageMargin
        width: parent.width - 2 * Theme.horizontalPageMargin
        text: root.errorText
    }
}
