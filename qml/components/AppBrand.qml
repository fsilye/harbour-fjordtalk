// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    AppBrand - the FjordTalk logo in a soft glow (HeroIcon), the name in
    large bold letters and a subtitle, centred.

    Properties:
        subtitle (string)  - the line under the name.
        logoSize (real)    - width and height of the logo.
        logoTop (real)     - space above the logo; defaults to 0.

    Example:
        AppBrand {
            width: parent.width
            logoSize: parent.width * 0.3
            subtitle: qsTr("Connect to a Mattermost server")
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Column {
    id: root

    property string subtitle
    property real logoSize: Theme.itemSizeHuge * 2
    property real logoTop

    HeroIcon {
        width: parent.width
        iconSize: root.logoSize
        iconTop: root.logoTop
    }

    Item {
        width: parent.width
        height: Theme.paddingLarge
    }

    Label {
        anchors.horizontalCenter: parent.horizontalCenter
        text: "FjordTalk"
        font.pixelSize: Theme.fontSizeExtraLarge
        font.bold: true
        color: Theme.primaryColor
    }

    Label {
        anchors.horizontalCenter: parent.horizontalCenter
        width: Math.min(implicitWidth, root.width - 2 * Theme.horizontalPageMargin)
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        text: root.subtitle
        font.pixelSize: Theme.fontSizeSmall
        color: Theme.highlightColor
    }
}
