// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    AppBrand - the FjordTalk logo with a soft glow behind it, the name in
    large bold letters and a subtitle, centred. The glow takes the
    ambience's highlight color in dark ambiences and is white in light
    ones, so it lights up the logo on both.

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

    readonly property bool lightAmbience: Theme.colorScheme === Theme.DarkOnLight

    Item {
        width: parent.width
        height: root.logoTop + root.logoSize + Theme.paddingLarge

        Glow {
            anchors.centerIn: logo
            width: logo.width * 2.4
            height: width
            color: root.lightAmbience ? "white" : Theme.highlightColor
            strength: root.lightAmbience ? 0.8 : 0.5
        }

        Image {
            id: logo

            anchors.horizontalCenter: parent.horizontalCenter
            y: root.logoTop
            width: root.logoSize
            height: width
            source: "../images/logo.png"
            sourceSize.width: width
            sourceSize.height: height
            smooth: true
        }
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
