// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    SearchBar - a clearly visible search box on a tinted band: a text field
    with a search button to its right, and a clear button while there is
    text. The search follows the typing (textChanged); the search button
    and the keyboard's Enter key close the keyboard.

    Properties:
        text (string)             - what is typed (alias of the field).
        placeholderText (string)  - shown while the field is empty.

    Functions: clear(), closeKeyboard().

    Example:
        SearchBar {
            width: parent.width
            placeholderText: qsTr("Search channels and people")
            onTextChanged: channelsModel.filter = text
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Rectangle {
    id: root

    property alias text: field.text
    property alias placeholderText: field.placeholderText

    function clear() {
        field.text = ""
    }

    function closeKeyboard() {
        field.focus = false
    }

    height: Math.max(field.height, searchButton.height) + Theme.paddingSmall
    color: Theme.rgba(Theme.highlightBackgroundColor, 0.12)

    TextField {
        id: field

        anchors {
            left: parent.left
            right: clearButton.visible ? clearButton.left : searchButton.left
            verticalCenter: parent.verticalCenter
        }
        inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
        EnterKey.iconSource: "image://theme/icon-m-search"
        EnterKey.onClicked: root.closeKeyboard()
    }

    IconButton {
        id: clearButton

        anchors.right: searchButton.left
        anchors.verticalCenter: parent.verticalCenter
        icon.source: "image://theme/icon-m-clear"
        visible: field.text.length > 0
        onClicked: root.clear()
    }

    IconButton {
        id: searchButton

        anchors.right: parent.right
        anchors.rightMargin: Theme.horizontalPageMargin - Theme.paddingMedium
        anchors.verticalCenter: parent.verticalCenter
        icon.source: "image://theme/icon-m-search"
        onClicked: field.activeFocus ? root.closeKeyboard() : field.forceActiveFocus()
    }
}
