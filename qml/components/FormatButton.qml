// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    FormatButton - a square toolbar button of the rich text editor, showing
    a letter ("B", "I", "H2") or a LineIcon. When "checked" (the format is
    on at the cursor) it has a highlight background.

    Properties:
        text (string)     - the letter(s); used when iconName is empty.
        iconName (string) - a LineIcon name ("link", "list-bullet", ...).
        checked (bool)    - the format is on.
        bold, italic (bool) - style of the letter.

    Signals: clicked() (from BackgroundItem).

    Example:
        FormatButton { text: "B"; bold: true; checked: helper.bold }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0
import "." // the FontScale singleton needs an explicit import

BackgroundItem {
    id: root

    property string text
    property string iconName
    property bool checked
    property bool bold
    property bool italic

    width: Theme.itemSizeSmall * Math.min(FontScale.factor, 1.3)
    height: width

    Rectangle {
        anchors.fill: parent
        anchors.margins: Theme.paddingSmall
        radius: Theme.paddingSmall
        color: Theme.rgba(Theme.highlightBackgroundColor, 0.35)
        visible: root.checked
    }

    Label {
        anchors.centerIn: parent
        text: root.text
        font.pixelSize: Theme.fontSizeMedium
        font.bold: root.bold
        font.italic: root.italic
        color: root.highlighted || root.checked ? Theme.highlightColor : Theme.primaryColor
        visible: root.iconName.length === 0
    }

    LineIcon {
        anchors.centerIn: parent
        name: root.iconName
        size: Theme.iconSizeSmallPlus * Math.min(FontScale.factor, 1.3)
        highlighted: root.highlighted || root.checked
        visible: root.iconName.length > 0
    }
}
