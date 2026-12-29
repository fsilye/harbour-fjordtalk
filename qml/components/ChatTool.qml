// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    ChatTool - a button of the tool row below a chat's text box, and a tile of
    its attach panel: a LineIcon with a short label below it. When "checked"
    (the panel is open, the rich text editor is on, a priority is chosen) the
    icon and label are in the highlight color with a faint background.

    Properties:
        iconName (string) - a LineIcon name ("attach", "camera", ...).
        text (string)     - the label below the icon.
        checked (bool)    - the tool is on.
        tile (bool)       - a larger tile with a rounded background (the
                            attach panel) instead of a plain button.

    Signals: clicked() (from BackgroundItem).

    Example:
        ChatTool { iconName: "camera"; text: qsTr("Camera") }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0
import "." // the FontScale singleton needs an explicit import

BackgroundItem {
    id: root

    property string iconName
    property string text
    property bool checked
    property bool tile

    readonly property bool lit: highlighted || checked
    readonly property real sizeFactor: Math.min(FontScale.factor, 1.3)

    height: column.height + 2 * (tile ? Theme.paddingLarge : Theme.paddingSmall)
    opacity: enabled ? 1.0 : Theme.opacityLow
    // The tile draws its own rounded highlight
    highlightedColor: tile ? "transparent" : Theme.rgba(Theme.highlightBackgroundColor, Theme.highlightBackgroundOpacity)

    Rectangle {
        anchors.fill: parent
        anchors.margins: root.tile ? 0 : Theme.paddingSmall / 2
        radius: Theme.paddingMedium
        color: root.tile ? Theme.rgba(Theme.highlightBackgroundColor, root.highlighted ? 0.35 : 0.12)
                         : Theme.rgba(Theme.highlightBackgroundColor, 0.25)
        visible: root.tile || root.checked
    }

    Column {
        id: column

        anchors.centerIn: parent
        width: parent.width - 2 * Theme.paddingSmall
        spacing: Theme.paddingSmall / 2

        LineIcon {
            anchors.horizontalCenter: parent.horizontalCenter
            name: root.iconName
            size: (root.tile ? Theme.iconSizeMedium : Theme.iconSizeSmallPlus) * root.sizeFactor
            highlighted: root.lit
        }

        Label {
            width: parent.width
            text: root.text
            horizontalAlignment: Text.AlignHCenter
            wrapMode: root.tile ? Text.Wrap : Text.NoWrap
            maximumLineCount: 2
            truncationMode: TruncationMode.Fade
            font.pixelSize: root.tile ? Theme.fontSizeExtraSmall : Theme.fontSizeTiny
            color: root.lit ? Theme.highlightColor : Theme.secondaryColor
        }
    }
}
