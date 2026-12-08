// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Asks when a message is to be sent: tomorrow or on Monday at nine, as in
// Mattermost Mobile (app/screens/scheduled_post_options, Copyright (c)
// 2015-present Mattermost, Inc., Apache-2.0), or any date and time.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Dialog {
    id: dialog

    property date when: morning(1)
    property bool past
    readonly property int daysToMonday: (8 - new Date().getDay()) % 7 || 7

    // Nine o'clock, so many days from now.
    function morning(days) {
        var now = new Date()
        return new Date(now.getFullYear(), now.getMonth(), now.getDate() + days, 9, 0)
    }

    function setWhen(time) {
        when = time
        checkTime()
    }

    function checkTime() {
        past = when.getTime() <= Date.now()
    }

    function askForDate() {
        var picker = pageStack.push("Sailfish.Silica.DatePickerDialog", { date: when })
        picker.accepted.connect(function() {
            setWhen(new Date(picker.year, picker.month - 1, picker.day,
                             when.getHours(), when.getMinutes()))
        })
    }

    function askForTime() {
        var picker = pageStack.push("Sailfish.Silica.TimePickerDialog",
                                    { hour: when.getHours(), minute: when.getMinutes() })
        picker.accepted.connect(function() {
            setWhen(new Date(when.getFullYear(), when.getMonth(), when.getDate(),
                             picker.hour, picker.minute))
        })
    }

    allowedOrientations: Orientation.All
    canAccept: !past

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingMedium

            DialogHeader {
                acceptText: qsTr("Schedule")
                title: qsTr("Schedule message")
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                preferredWidth: Theme.buttonWidthLarge
                text: qsTr("Tomorrow at %1")
                      .arg(Qt.formatTime(dialog.morning(1), Qt.DefaultLocaleShortDate))
                onClicked: dialog.setWhen(dialog.morning(1))
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                preferredWidth: Theme.buttonWidthLarge
                text: qsTr("Monday at %1")
                      .arg(Qt.formatTime(dialog.morning(1), Qt.DefaultLocaleShortDate))
                visible: dialog.daysToMonday > 1
                onClicked: dialog.setWhen(dialog.morning(dialog.daysToMonday))
            }

            ValueButton {
                label: qsTr("Date")
                value: Qt.formatDate(dialog.when, Qt.DefaultLocaleLongDate)
                onClicked: dialog.askForDate()
            }

            ValueButton {
                label: qsTr("Time")
                value: Qt.formatTime(dialog.when, Qt.DefaultLocaleShortDate)
                onClicked: dialog.askForTime()
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: dialog.past ? qsTr("Choose a time that has not passed.") : ""
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("The server sends the message, also when the phone is off. "
                           + "Until then it is in the chat list, where you can delete it.")
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryHighlightColor
            }
        }

        VerticalScrollDecorator {}
    }

    // The chosen time may pass while the dialog is open.
    Timer {
        interval: 1000
        repeat: true
        running: dialog.status === PageStatus.Active && Qt.application.active
        onTriggered: dialog.checkTime()
    }
}
