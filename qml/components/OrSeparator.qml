// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    OrSeparator - a horizontal rule with a short word in the middle, used
    between alternative actions (the password form and SSO buttons).

    Properties:
        text (string) - the word in the middle, e.g. qsTr("or").

    Example:
        OrSeparator {
            width: parent.width
            text: qsTr("or")
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Item {
    id: root

    property alias text: label.text

    height: label.height

    Separator {
        anchors {
            left: parent.left
            leftMargin: Theme.horizontalPageMargin
            right: label.left
            rightMargin: Theme.paddingMedium
            verticalCenter: parent.verticalCenter
        }
        color: Theme.secondaryColor
    }

    Label {
        id: label

        anchors.centerIn: parent
        color: Theme.secondaryColor
        font.pixelSize: Theme.fontSizeSmall
    }

    Separator {
        anchors {
            left: label.right
            leftMargin: Theme.paddingMedium
            right: parent.right
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
        color: Theme.secondaryColor
    }
}
