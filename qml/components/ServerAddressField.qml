// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    ServerAddressField - the server address input of the login page, drawn
    to the FjordTalk design: the server icon in front, the address with a
    faded "https://" before it, a highlight line under it and the label
    below. The user types only the host; typing an address with its own
    scheme ("http://...") hides the faded prefix. All colors come from the
    ambience.

    Properties:
        address (string, read-only) - the full address, "https://" added
                                      when the user left it out.
        label (string)              - the text below the line.
        placeholderText (string)    - shown while empty.

    Signals:
        accepted() - Enter was pressed.

    Functions:
        setAddress(url) - shows a saved address (its "https://" is hidden).

    Example:
        ServerAddressField {
            width: parent.width
            label: qsTr("Server address")
            onAccepted: backend.connectToServer(address)
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0
import "." // the FontScale singleton needs an explicit import

Item {
    id: root

    readonly property string prefix: "https://"
    readonly property bool showPrefix: input.text.indexOf("://") < 0
    readonly property string address: showPrefix && input.text.length > 0 ? prefix + input.text
                                                                          : input.text
    property alias label: labelText.text
    property string placeholderText: "mattermost.example.com"

    signal accepted()

    function setAddress(url) {
        input.text = url.indexOf(prefix) === 0 ? url.substring(prefix.length) : url
    }

    height: labelText.y + labelText.height + Theme.paddingSmall

    LineIcon {
        id: icon

        name: "server"
        size: Theme.iconSizeSmallPlus * FontScale.factor
        color: Theme.secondaryHighlightColor
        highlighted: input.activeFocus
        anchors.left: parent.left
        anchors.leftMargin: Theme.horizontalPageMargin
        anchors.verticalCenter: textRow.verticalCenter
    }

    Row {
        id: textRow

        anchors.left: icon.right
        anchors.leftMargin: Theme.paddingLarge
        anchors.right: parent.right
        anchors.rightMargin: Theme.horizontalPageMargin
        y: Theme.paddingMedium

        Label {
            id: prefixLabel

            text: root.prefix
            font.pixelSize: Theme.fontSizeMedium
            color: Theme.secondaryColor
            visible: root.showPrefix
        }

        TextInput {
            id: input

            width: textRow.width - (prefixLabel.visible ? prefixLabel.width : 0)
            clip: true
            font.pixelSize: Theme.fontSizeMedium
            font.family: Theme.fontFamily
            color: Theme.primaryColor
            selectionColor: Theme.rgba(Theme.highlightColor, 0.4)
            selectedTextColor: Theme.highlightColor
            inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase
                              | Qt.ImhNoPredictiveText
            onAccepted: root.accepted()

            Label {
                text: root.placeholderText
                font.pixelSize: Theme.fontSizeMedium
                color: Theme.secondaryColor
                visible: input.text.length === 0
            }
        }
    }

    Rectangle {
        id: line

        anchors.left: textRow.left
        anchors.right: textRow.right
        anchors.top: textRow.bottom
        anchors.topMargin: Theme.paddingMedium
        height: input.activeFocus ? 3 : 2
        color: Theme.highlightColor
    }

    Label {
        id: labelText

        anchors.left: textRow.left
        anchors.top: line.bottom
        anchors.topMargin: Theme.paddingSmall
        font.pixelSize: Theme.fontSizeSmall
        color: Theme.highlightColor
    }

    // Taps on the icon or the label also start typing.
    MouseArea {
        anchors.fill: parent
        z: -1
        onClicked: input.forceActiveFocus()
    }
}
