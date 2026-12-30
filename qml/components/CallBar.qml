// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    CallBar - the green line at the top of the screen while the user is in a
    call and another page is shown (mockup K4 of 2026-12-29): "In a call ·
    04:12 · tap to go back". Tapping it emits clicked. It takes no room while
    hidden. Grows with the system text size.

    Properties:
        text (string) - the line, such as "In a call · 04:12".
        shown (bool)  - the bar is shown.

    Signals:
        clicked()

    Example:
        CallBar {
            width: parent.width
            shown: true
            text: "In a call · 04:12"
            onClicked: showCall()
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

BackgroundItem {
    id: root

    property string text
    property bool shown

    // Mattermost's green for a call, as in the mockups.
    readonly property color callColor: "#5fd38a"

    height: shown ? Math.max(Theme.itemSizeExtraSmall * 0.6, label.height + Theme.paddingSmall * 2) : 0
    visible: shown
    highlightedColor: Theme.rgba(callColor, 0.5)

    Rectangle {
        anchors.fill: parent
        color: Theme.rgba(root.callColor, 0.85)
    }

    Label {
        id: label

        anchors {
            left: parent.left
            right: parent.right
            leftMargin: Theme.horizontalPageMargin
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
        horizontalAlignment: Text.AlignHCenter
        text: root.text
        truncationMode: TruncationMode.Fade
        font.pixelSize: Theme.fontSizeExtraSmall
        color: "black"
    }
}
