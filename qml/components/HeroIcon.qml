// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    HeroIcon - a large centred icon in a soft Glow at the top of a page:
    the FjordTalk app logo, or one of FjordTalk's line icons (LineIcon) in
    the highlight color. The glow takes the ambience's highlight color, and
    is white in light ambiences. Always shown - never hide it based on the
    text size.

    Properties:
        name (string)    - a LineIcon name ("server", "team"); empty for
                           the app logo.
        iconSize (real)  - width and height; defaults to 256 scaled pixels.
        iconTop (real)   - space above the icon; defaults to 0.
        glow (bool)      - the soft light behind it; defaults to true.

    Example:
        HeroIcon { width: parent.width; name: "server" }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Item {
    id: root

    property string name
    property real iconSize: 256 * Theme.pixelRatio
    property real iconTop
    property bool glow: true

    readonly property bool lightAmbience: Theme.colorScheme === Theme.DarkOnLight

    height: iconTop + iconSize + Theme.paddingLarge

    Glow {
        anchors.centerIn: icon
        width: icon.width * 2.4
        height: width
        color: root.lightAmbience ? "white" : Theme.highlightColor
        strength: root.lightAmbience ? 0.8 : 0.5
        visible: root.glow
    }

    Item {
        id: icon

        anchors.horizontalCenter: parent.horizontalCenter
        y: root.iconTop
        width: root.iconSize
        height: width

        Image {
            anchors.fill: parent
            source: "../images/logo.png"
            sourceSize.width: width
            sourceSize.height: height
            smooth: true
            visible: root.name.length === 0
        }

        LineIcon {
            anchors.fill: parent
            name: root.name
            size: parent.width
            color: Theme.highlightColor
            visible: root.name.length > 0
        }
    }
}
