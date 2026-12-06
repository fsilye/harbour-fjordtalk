// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    WorkingDayEditor - the working hours of one weekday: a switch with the
    day's name and, while it is on, the start and end time (each opens the
    system time picker, 24 hours) and where the user works: at the office
    or at home, each shown with its emoji. It changes nothing itself: it
    asks with changeRequested(values), and the owner saves and sets the
    properties.

    Properties:
        dayName (string)     - e.g. "Monday".
        working (bool)       - the day is a working day.
        start (string)       - "HH:mm".
        end (string)         - "HH:mm".
        place (string)       - "office" or "home".
        officeIcon (url)     - picture for the office (e.g. the "office" emoji).
        homeIcon (url)       - picture for working at home ("house_with_garden").

    Signals:
        changeRequested(var values) - e.g. { enabled: false } or { start: "07:30" }.

    Example:
        WorkingDayEditor {
            width: parent.width
            dayName: qsTr("Monday")
            working: day.enabled; start: day.start; end: day.end; place: day.place
            onChangeRequested: myProfile.setWorkingDay(0, values)
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Column {
    id: root

    property string dayName
    property bool working
    property string start
    property string end
    property string place
    property url officeIcon
    property url homeIcon

    signal changeRequested(var values)

    function pickTime(key, current) {
        var parts = current.split(":")
        var dialog = pageStack.push("Sailfish.Silica.TimePickerDialog", {
            hour: parseInt(parts[0], 10),
            minute: parseInt(parts[1], 10),
            hourMode: DateTime.TwentyFourHours
        })
        dialog.accepted.connect(function() {
            var values = {}
            values[key] = Qt.formatTime(dialog.time, "hh:mm")
            root.changeRequested(values)
        })
    }

    TextSwitch {
        text: root.dayName
        description: root.working
                     ? root.start + " – " + root.end + " · "
                       + (root.place === "home" ? qsTr("Home office") : qsTr("Office"))
                     : qsTr("Off")
        checked: root.working
        automaticCheck: false
        onClicked: root.changeRequested({ enabled: !root.working })
    }

    Row {
        width: parent.width
        visible: root.working

        ValueButton {
            width: parent.width / 2
            label: qsTr("Start")
            value: root.start
            onClicked: root.pickTime("start", root.start)
        }

        ValueButton {
            width: parent.width / 2
            label: qsTr("End")
            value: root.end
            onClicked: root.pickTime("end", root.end)
        }
    }

    Row {
        x: Theme.horizontalPageMargin
        width: parent.width - 2 * Theme.horizontalPageMargin
        spacing: Theme.paddingMedium
        visible: root.working

        Repeater {
            model: [
                { key: "office", text: qsTr("Office"), icon: root.officeIcon },
                { key: "home", text: qsTr("Home office"), icon: root.homeIcon }
            ]

            BackgroundItem {
                readonly property bool chosen: root.place === modelData.key

                width: (parent.width - Theme.paddingMedium) / 2
                height: Theme.itemSizeSmall
                highlighted: down || chosen
                onClicked: root.changeRequested({ place: modelData.key })

                Row {
                    anchors.centerIn: parent
                    spacing: Theme.paddingSmall

                    Image {
                        width: Theme.iconSizeSmall
                        height: width
                        anchors.verticalCenter: parent.verticalCenter
                        sourceSize.width: width
                        sourceSize.height: height
                        source: modelData.icon
                    }

                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.text
                        font.pixelSize: Theme.fontSizeSmall
                        color: parent.parent.chosen ? Theme.highlightColor : Theme.primaryColor
                    }
                }
            }
        }
    }
}
