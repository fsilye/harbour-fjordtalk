// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    LogoHeader - a Silica PageHeader with the FjordTalk app icon as a logo
    at its left, vertically centred on the header. Use it in place of
    PageHeader at the top of a page.

    Properties:
        title (string)       - the header title (right-aligned, as usual).
        description (string) - the line under the title; optional.
        logoSize (real)      - defaults to Theme.iconSizeLarge.

    Example:
        LogoHeader { title: qsTr("Add server") }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Item {
    id: root

    property alias title: header.title
    property alias description: header.description
    property real logoSize: Theme.iconSizeLarge

    width: parent ? parent.width : Screen.width
    height: Math.max(header.height, logoSize + 2 * Theme.paddingMedium)

    PageHeader {
        id: header

        width: parent.width
    }

    Image {
        anchors.left: parent.left
        anchors.leftMargin: Theme.horizontalPageMargin
        anchors.verticalCenter: header.verticalCenter
        width: root.logoSize
        height: width
        source: "../images/logo.png"
        sourceSize.width: width
        sourceSize.height: height
        smooth: true
    }
}
