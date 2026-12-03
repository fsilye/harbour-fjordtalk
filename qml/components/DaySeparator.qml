// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    DaySeparator - a centred day label between two thin lines, shown above
    the first chat message of a day: "TODAY", "YESTERDAY" or the date.

    Properties:
        date (date) - any moment of the day to show.

    Example:
        DaySeparator { width: parent.width; date: new Date() }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Item {
    id: root

    property var date

    function dayText(day) {
        if (!day)
            return ""
        var today = new Date()
        var yesterday = new Date(today.getFullYear(), today.getMonth(), today.getDate() - 1)
        if (day.toDateString() === today.toDateString())
            return qsTr("Today")
        if (day.toDateString() === yesterday.toDateString())
            return qsTr("Yesterday")
        return Qt.formatDate(day, Qt.DefaultLocaleLongDate)
    }

    height: label.height + 2 * Theme.paddingMedium

    Rectangle {
        anchors {
            left: parent.left
            leftMargin: Theme.horizontalPageMargin
            right: label.left
            rightMargin: Theme.paddingMedium
            verticalCenter: label.verticalCenter
        }
        height: 1
        color: Theme.secondaryColor
    }

    Label {
        id: label

        anchors.centerIn: parent
        text: root.dayText(root.date)
        font.pixelSize: Theme.fontSizeExtraSmall
        font.bold: true
        font.capitalization: Font.AllUppercase
        color: Theme.secondaryColor
    }

    Rectangle {
        anchors {
            left: label.right
            leftMargin: Theme.paddingMedium
            right: parent.right
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: label.verticalCenter
        }
        height: 1
        color: Theme.secondaryColor
    }
}
