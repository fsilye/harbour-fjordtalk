// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

import QtQuick 2.0
import Sailfish.Silica 1.0

CoverBackground {
    Column {
        width: parent.width - 2 * Theme.paddingLarge
        anchors.centerIn: parent
        spacing: Theme.paddingMedium

        Image {
            width: Theme.iconSizeLarge
            height: width
            anchors.horizontalCenter: parent.horizontalCenter
            source: "../images/logo.png"
            sourceSize.width: width
            sourceSize.height: height
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: "FjordTalk"
            color: Theme.highlightColor
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: session.loggedIn ? session.accountSiteName : qsTr("Not logged in")
            truncationMode: TruncationMode.Fade
            color: Theme.secondaryColor
            font.pixelSize: Theme.fontSizeSmall
        }
    }
}
