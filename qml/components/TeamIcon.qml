// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    TeamIcon - a rounded square showing the first two letters of a team's
    display name, like the team icons in the Mattermost apps.

    Properties:
        displayName (string) - the team's display name.
        size (real)          - width and height; defaults to Theme.iconSizeMedium.

    Example:
        TeamIcon {
            displayName: "Fjord Crew"
            size: Theme.iconSizeLarge
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Rectangle {
    id: root

    property string displayName
    property real size: Theme.iconSizeMedium

    width: size
    height: size
    radius: size / 5
    color: Theme.rgba(Theme.highlightBackgroundColor, Theme.highlightBackgroundOpacity)

    Label {
        anchors.centerIn: parent
        text: root.displayName.replace(/\s/g, "").substring(0, 2)
        font.pixelSize: root.size * 0.4
        font.bold: true
        color: Theme.highlightColor
    }
}
