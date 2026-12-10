// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    SearchBar - a search box on a transparent background: a text field
    with a search button to its right, and a clear button while there is
    text. The search can follow the typing (textChanged); the keyboard's
    Enter key, and the search button while the keyboard is open, emit
    accepted() and close the keyboard. The search button opens the
    keyboard when it is closed.

    Properties:
        text (string)             - what is typed (alias of the field).
        placeholderText (string)  - shown while the field is empty.

    Signals:
        accepted() - Enter or the search button: search now.

    Functions: clear(), closeKeyboard(), openKeyboard().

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

    function openKeyboard() {
        field.forceActiveFocus()
    }

    function accept() {
        accepted()
        closeKeyboard()
    }

    signal accepted()

    height: Math.max(field.height, searchButton.height) + Theme.paddingSmall
    color: "transparent"

    TextField {
        id: field

        anchors {
            left: parent.left
            right: clearButton.visible ? clearButton.left : searchButton.left
            verticalCenter: parent.verticalCenter
        }
        inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
        EnterKey.iconSource: "image://theme/icon-m-search"
        EnterKey.onClicked: root.accept()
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
        onClicked: field.activeFocus ? root.accept() : root.openKeyboard()
    }
}
