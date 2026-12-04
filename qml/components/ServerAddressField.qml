// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    ServerAddressField - the server address input of the login page: the
    server icon (LineIcon) in front, a faded "https://" before the text and
    the label below. The user types only the host; typing an address with
    its own scheme ("http://...") hides the faded prefix. All colors come
    from the ambience.

    Properties:
        address (string, read-only) - the full address, "https://" added
                                      when the user left it out.
        acceptEnabled (bool)        - whether Enter may accept.
        label (string)              - the text below the field.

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

Item {
    id: root

    readonly property string prefix: "https://"
    readonly property bool showPrefix: field.text.indexOf("://") < 0
    readonly property string address: showPrefix && field.text.length > 0 ? prefix + field.text
                                                                          : field.text
    property bool acceptEnabled: true
    property alias label: field.label

    signal accepted()

    function setAddress(url) {
        field.text = url.indexOf(prefix) === 0 ? url.substring(prefix.length) : url
    }

    height: field.height

    LineIcon {
        id: icon

        y: Theme.paddingSmall
        name: "server"
        size: Theme.iconSizeSmallPlus * FontScale.factor
        highlighted: field.activeFocus
        anchors.left: parent.left
        anchors.leftMargin: Theme.horizontalPageMargin
    }

    TextField {
        id: field

        anchors.left: icon.right
        anchors.right: parent.right
        textLeftMargin: Theme.paddingMedium + (root.showPrefix ? prefixLabel.width : 0)
        placeholderText: "mattermost.example.com"
        inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
        EnterKey.enabled: text.length > 0 && root.acceptEnabled
        EnterKey.iconSource: "image://theme/icon-m-enter-accept"
        EnterKey.onClicked: root.accepted()

        Label {
            id: prefixLabel

            x: Theme.paddingMedium
            y: field.textTopMargin !== undefined ? field.textTopMargin : Theme.paddingSmall
            text: root.prefix
            font.pixelSize: Theme.fontSizeMedium
            color: Theme.secondaryColor
            visible: root.showPrefix
        }
    }
}
