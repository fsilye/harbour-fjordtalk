// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    CountBadge - a small rounded badge with a number, e.g. unread messages.
    Hidden (and zero-width) while count is 0. "emphasized" uses the
    highlight color, e.g. when someone mentioned the user.

    Properties:
        count (int)        - the number to show; 0 hides the badge.
        emphasized (bool)  - stronger color.

    Example:
        CountBadge { count: model.unreadCount; emphasized: model.mentionCount > 0 }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Rectangle {
    id: root

    property int count
    property bool emphasized

    width: count > 0 ? Math.max(height, label.implicitWidth + 2 * Theme.paddingSmall) : 0
    height: label.implicitHeight + Theme.paddingSmall
    radius: height / 2
    color: emphasized ? Theme.highlightBackgroundColor
                      : Theme.rgba(Theme.primaryColor, Theme.opacityFaint)
    visible: count > 0

    Label {
        id: label

        anchors.centerIn: parent
        text: root.count > 999 ? "999+" : root.count
        font.pixelSize: Theme.fontSizeExtraSmall
        font.bold: true
        color: Theme.primaryColor
    }
}
