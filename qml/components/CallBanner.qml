// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    CallBanner - "Call going on" at the top of a chat (mockup K1 of
    2026-12-29): a rounded green band with a green dot, the heading and a
    line below it, such as who is in the call and when it started. It takes
    no room while hidden. Grows with the system text size.

    Properties:
        text (string)    - the line below the heading; hidden when empty.
        shown (bool)     - a call goes on.
        actionText (string) - the button on the right, such as "Join";
                           no button when empty.

    Signals:
        actionClicked()  - the button was tapped.

    Example:
        CallBanner {
            width: parent.width
            shown: true
            text: "kari and ola · 12:40"
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Item {
    id: root

    property string text
    property bool shown
    property string actionText

    signal actionClicked()

    // Mattermost's green for a call going on, as in the mockups.
    readonly property color callColor: "#5fd38a"

    height: shown ? band.height + Theme.paddingSmall : 0
    visible: shown
    clip: true

    Rectangle {
        id: band

        x: Theme.horizontalPageMargin
        y: Theme.paddingSmall
        width: parent.width - 2 * x
        height: Math.max(Theme.itemSizeSmall, texts.height + 2 * Theme.paddingMedium)
        radius: Theme.paddingLarge
        color: Theme.rgba(root.callColor, 0.16)

        Rectangle {
            id: dot

            x: Theme.paddingLarge
            width: Theme.paddingMedium
            height: width
            radius: width / 2
            color: root.callColor
            anchors.verticalCenter: parent.verticalCenter
        }

        Column {
            id: texts

            anchors {
                left: dot.right
                leftMargin: Theme.paddingMedium
                right: action.visible ? action.left : parent.right
                rightMargin: Theme.paddingLarge
                verticalCenter: parent.verticalCenter
            }

            Label {
                width: parent.width
                text: qsTr("Call going on")
                truncationMode: TruncationMode.Fade
                color: Theme.primaryColor
            }

            Label {
                width: parent.width
                text: root.text
                truncationMode: TruncationMode.Fade
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryColor
                visible: text.length > 0
            }
        }

        Button {
            id: action

            anchors {
                right: parent.right
                rightMargin: Theme.paddingMedium
                verticalCenter: parent.verticalCenter
            }
            visible: root.actionText.length > 0
            text: root.actionText
            preferredWidth: Theme.buttonWidthExtraSmall
            color: Theme.primaryColor
            backgroundColor: Theme.rgba(root.callColor, 0.6)
            onClicked: root.actionClicked()
        }
    }
}
