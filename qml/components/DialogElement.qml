// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    DialogElement - one field of an integration's interactive dialog: a
    text field ("text"; subtypes "number", "email", "tel", "url",
    "password"), a text area ("textarea"), a switch ("bool"), or a menu of
    options ("select", "radio"). A menu of users or channels the server
    knows ("dataSource") cannot be shown; it says so. Below it the help text
    and errorText.

    Properties:
        element (var)      - { name, displayName, type, subtype, placeholder,
                             helpText, optional, minLength, maxLength,
                             options: [{ text, value }], dataSource }, as
                             integrations.dialog's elements.
        value (var)        - what is entered: a string, or a bool for a
                             switch. Set it to start with; it follows the
                             editing.
        errorText (string) - from the integration.
        valid (bool, read-only) - required and length rules are met.

    Example:
        DialogElement {
            width: parent.width
            element: { "name": "q", "displayName": "Question", "type": "text" }
            value: ""
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Column {
    id: root

    property var element: ({})
    property var value
    property string errorText

    readonly property bool menu: element.type === "select" || element.type === "radio"
    readonly property bool unsupported: menu && (element.dataSource || "").length > 0
    readonly property bool valid: isValid(value)
    readonly property string label: element.optional
                                    ? qsTr("%1 (optional)").arg(element.displayName)
                                    : element.displayName
    readonly property var hints: ({
        "number": Qt.ImhFormattedNumbersOnly, "email": Qt.ImhEmailCharactersOnly,
        "tel": Qt.ImhDialableCharactersOnly, "url": Qt.ImhUrlCharactersOnly
    })

    function textOf(given) {
        return given === undefined || given === null ? "" : String(given)
    }

    // Only a change by the user is passed on, so the editors' bindings to
    // value do not go round in circles.
    function edit(given) {
        if (given !== value)
            value = given
    }

    function isValid(given) {
        var text = textOf(given)
        if (element.type === "bool")
            return true
        if (!element.optional && text.length === 0)
            return false
        if (element.minLength > 0 && text.length > 0 && text.length < element.minLength)
            return false
        return !(element.maxLength > 0 && text.length > element.maxLength)
    }

    // The menu's rows: an empty one first when nothing need be chosen.
    function menuOptions() {
        var options = element.options || []
        return element.optional ? [{ text: qsTr("None"), value: "" }].concat(options) : options
    }

    function indexOf(given) {
        var options = menuOptions()
        for (var i = 0; i < options.length; ++i) {
            if (options[i].value === given)
                return i
        }
        return element.optional ? 0 : -1
    }

    Loader {
        width: parent.width
        sourceComponent: root.unsupported ? unsupportedField
                         : root.menu ? menuField
                         : root.element.type === "bool" ? switchField
                         : root.element.type === "textarea" ? areaField : textField
    }

    Label {
        x: Theme.horizontalPageMargin
        width: parent.width - 2 * x
        text: root.element.helpText || ""
        wrapMode: Text.Wrap
        font.pixelSize: Theme.fontSizeExtraSmall
        color: Theme.secondaryColor
        visible: text.length > 0 && root.element.type !== "bool"
    }

    ErrorLabel {
        x: Theme.horizontalPageMargin
        width: parent.width - 2 * x
        text: root.errorText
    }

    Component {
        id: textField

        TextField {
            label: root.label
            placeholderText: root.element.placeholder || root.label
            text: root.textOf(root.value)
            echoMode: root.element.subtype === "password" ? TextInput.Password : TextInput.Normal
            inputMethodHints: root.hints[root.element.subtype] || Qt.ImhNone
            onTextChanged: root.edit(text)
        }
    }

    Component {
        id: areaField

        TextArea {
            label: root.label
            placeholderText: root.element.placeholder || root.label
            text: root.textOf(root.value)
            onTextChanged: root.edit(text)
        }
    }

    Component {
        id: switchField

        TextSwitch {
            text: root.element.displayName
            description: root.element.helpText || root.element.placeholder || ""
            checked: root.value === true
            onCheckedChanged: root.edit(checked)
        }
    }

    Component {
        id: menuField

        ComboBox {
            id: combo

            label: root.label
            currentIndex: root.indexOf(root.value)
            menu: ContextMenu {
                Repeater {
                    model: root.menuOptions()

                    MenuItem {
                        text: modelData.text
                        onClicked: root.edit(modelData.value)
                    }
                }
            }
        }
    }

    Component {
        id: unsupportedField

        Label {
            x: Theme.horizontalPageMargin
            width: parent ? parent.width - 2 * x : 0
            text: qsTr("%1: FjordTalk cannot show this choice.").arg(root.element.displayName)
            wrapMode: Text.Wrap
            color: Theme.secondaryHighlightColor
        }
    }
}
