// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    TeamDelegate - a list row for one team: the team icon (LineIcon), the
    display name and (when set) the description. Emits ListItem's clicked()
    as usual. The icon and row height grow with the system text size (see
    FontScale).

    Properties:
        displayName (string) - the team's display name.
        description (string) - optional one-line description.

    Example:
        delegate: TeamDelegate {
            displayName: model.displayName
            description: model.description
            onClicked: console.log("open", model.teamId)
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0
import "." // the FontScale singleton needs an explicit import

ListItem {
    id: root

    property string displayName
    property string description

    contentHeight: Math.max(Theme.itemSizeMedium, texts.height + 2 * Theme.paddingMedium)

    LineIcon {
        id: icon

        name: "team"
        size: Theme.iconSizeMedium * FontScale.factor
        highlighted: root.highlighted

        anchors {
            left: parent.left
            leftMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
    }

    Column {
        id: texts

        anchors {
            left: icon.right
            leftMargin: Theme.paddingLarge
            right: parent.right
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }

        Label {
            width: parent.width
            text: root.displayName
            truncationMode: TruncationMode.Fade
            color: root.highlighted ? Theme.highlightColor : Theme.primaryColor
        }

        Label {
            width: parent.width
            text: root.description
            truncationMode: TruncationMode.Fade
            font.pixelSize: Theme.fontSizeExtraSmall
            color: root.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
            visible: text.length > 0
        }
    }
}
