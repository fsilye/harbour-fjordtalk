// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// "Clear after": when a status ends. keys are the choices, in menu order:
// "" (Don't clear), "thirty_minutes", "one_hour", "four_hours", "today",
// "this_week", "tomorrow". key is the one in force; picking one emits
// chosen(key), and the box keeps following key (sync() puts it back when
// a change was refused). picked is the one shown, "" when key is none of
// the keys (an end set elsewhere; description then tells it).
import QtQuick 2.0
import Sailfish.Silica 1.0

ComboBox {
    id: box

    property var keys: [""]
    property string key
    readonly property string picked: currentIndex >= 0 ? keys[currentIndex] : ""

    signal chosen(string key)

    function textFor(k) {
        switch (k) {
        case "thirty_minutes": return qsTr("30 minutes")
        case "one_hour": return qsTr("1 hour")
        case "four_hours": return qsTr("4 hours")
        case "today": return qsTr("Today")
        case "this_week": return qsTr("This week")
        case "tomorrow": return qsTr("Tomorrow")
        default: return qsTr("Don't clear")
        }
    }

    function sync() {
        currentIndex = keys.indexOf(key)
    }

    label: qsTr("Clear after")
    currentIndex: keys.indexOf(key)
    onKeyChanged: sync()

    menu: ContextMenu {
        Repeater {
            model: box.keys

            MenuItem {
                text: box.textFor(modelData)
                onClicked: box.chosen(modelData)
            }
        }
    }
}
