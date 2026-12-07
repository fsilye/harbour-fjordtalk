// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    CategoryHeader - the heading of a list section, like Silica's
    SectionHeader, that can also be tapped to collapse or open the section:
    an arrow then points right when it is collapsed and down when it is open.
    Emits clicked() as usual. Grows with the system text size.

    Properties:
        text (string)
        collapsible (bool) - has the arrow and can be tapped.
        collapsed (bool)

    Example:
        section.delegate: CategoryHeader {
            text: section
            collapsible: true
            onClicked: console.log("collapse or open " + section)
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0
import "." // the FontScale singleton needs an explicit import

BackgroundItem {
    id: root

    property string text
    property bool collapsible
    property bool collapsed

    width: parent ? parent.width : 0
    height: Math.max(Theme.itemSizeExtraSmall, label.height + 2 * Theme.paddingSmall)
    enabled: collapsible

    Label {
        id: label

        anchors {
            left: parent.left
            leftMargin: Theme.horizontalPageMargin
            right: arrow.visible ? arrow.left : parent.right
            rightMargin: arrow.visible ? Theme.paddingSmall : Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
        text: root.text
        textFormat: Text.PlainText
        horizontalAlignment: Text.AlignRight
        truncationMode: TruncationMode.Fade
        font.pixelSize: Theme.fontSizeSmall
        color: Theme.highlightColor
    }

    HighlightImage {
        id: arrow

        anchors {
            right: parent.right
            rightMargin: Theme.horizontalPageMargin - Theme.paddingSmall
            verticalCenter: parent.verticalCenter
        }
        width: Theme.iconSizeSmall * FontScale.factor
        height: width
        sourceSize.width: width
        sourceSize.height: height
        source: "image://theme/icon-m-right"
        rotation: root.collapsed ? 0 : 90
        color: Theme.highlightColor
        visible: root.collapsible
    }
}
