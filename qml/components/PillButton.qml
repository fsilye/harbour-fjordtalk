// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    PillButton - a wide, fully rounded button filled with a translucent
    highlight color, the main action of a page (e.g. "Connect"). Colors
    come from the ambience; it is brighter while pressed and faded when
    disabled.

    Properties:
        text (string)  - the button text.
        enabled (bool) - as for any Item.

    Signals:
        clicked()

    Example:
        PillButton {
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width * 0.6
            text: qsTr("Connect")
            onClicked: backend.connect()
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

MouseArea {
    id: root

    property alias text: label.text

    readonly property bool down: pressed && containsMouse

    width: Math.max(Theme.buttonWidthMedium, label.implicitWidth + 4 * Theme.paddingLarge)
    height: Math.max(Theme.itemSizeSmall, label.implicitHeight + 2 * Theme.paddingMedium)
    opacity: enabled ? 1.0 : Theme.opacityLow

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: Theme.rgba(Theme.highlightColor, root.down ? 0.55 : 0.35)
    }

    Label {
        id: label

        anchors.centerIn: parent
        width: Math.min(implicitWidth, root.width - 2 * Theme.paddingLarge)
        truncationMode: TruncationMode.Fade
        font.pixelSize: Theme.fontSizeMedium
        color: root.down ? Theme.highlightColor : Theme.primaryColor
    }
}
