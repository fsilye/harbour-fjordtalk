// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    PageHint - a short, quiet hint centred near the bottom of a page, e.g.
    how to reach the next page. It places itself inside the page margins,
    Theme.paddingLarge * 2 above the bottom of its parent (the page).

    Properties: those of Label; set text.

    Example:
        PageHint { text: qsTr("Swipe back to Servers") }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Label {
    x: Theme.horizontalPageMargin
    y: parent ? parent.height - height - 2 * Theme.paddingLarge : 0
    width: (parent ? parent.width : implicitWidth) - 2 * Theme.horizontalPageMargin
    horizontalAlignment: Text.AlignHCenter
    wrapMode: Text.Wrap
    font.pixelSize: Theme.fontSizeExtraSmall
    color: Theme.secondaryColor
}
