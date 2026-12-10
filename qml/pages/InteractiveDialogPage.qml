// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// An integration's interactive dialog (integrations.dialog), such as
// creating a poll with /poll or adding an option to one: its title,
// introduction and fields (DialogElement). Accepting sends what is entered
// (integrations.submitDialog); when the integration finds errors the app
// opens the dialog again with them and with what was entered. Going back
// cancels it. harbour-fjordtalk.qml opens it (objectName "integrationDialog").
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Dialog {
    id: page

    readonly property var spec: integrations.dialog
    // A copy, so that editing does not change integrations.values.
    property var values: startValues()

    function setValue(name, value) {
        values[name] = value
    }

    function allValid() {
        for (var i = 0; i < elements.count; ++i) {
            var item = elements.itemAt(i)
            if (item && !item.valid)
                return false
        }
        return true
    }

    function startValues() {
        var copy = {}
        var given = integrations.values
        for (var name in given)
            copy[name] = given[name]
        return copy
    }

    objectName: "integrationDialog"
    allowedOrientations: Orientation.All
    canAccept: !integrations.busy && allValid()
    onAccepted: integrations.submitDialog(values)
    onRejected: integrations.cancelDialog()

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingMedium

            DialogHeader {
                title: page.spec.title || ""
                acceptText: page.spec.submitLabel || qsTr("Submit")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                text: page.spec.introduction || ""
                textFormat: Text.StyledText
                wrapMode: Text.Wrap
                linkColor: Theme.highlightColor
                color: Theme.highlightColor
                visible: text.length > 0
                onLinkActivated: Qt.openUrlExternally(link)
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                text: integrations.errorText
            }

            Repeater {
                id: elements

                model: page.spec.elements || []

                DialogElement {
                    width: column.width
                    element: modelData
                    value: page.values[modelData.name]
                    errorText: integrations.errors[modelData.name] || ""
                    onValueChanged: page.setValue(modelData.name, value)
                }
            }
        }

        VerticalScrollDecorator {}
    }
}
