// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    PersonDetails - what is known about a person: the profile picture, then
    username, full name, nickname, position and local time, each only when
    known. Grows with the system text size.

    Properties:
        details (var)      - { userId, username, fullName, nickname,
                             position, avatarUrl, bot }, as ChannelInfo and
                             UserProfile give them.
        status (string)    - "online", "away", "dnd", "offline" or empty:
                             a StatusDot on the picture and a Status line.
        localTime (string) - the time where the person is; empty: unknown.

    Example:
        PersonDetails {
            width: parent.width
            details: userProfile.details
            localTime: "14:05 CET"
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0
import "." // the FontScale singleton needs an explicit import

Column {
    id: root

    property var details: ({})
    property string localTime

    property string status

    spacing: Theme.paddingMedium

    // The dot is beside the picture, not in it: Avatar cuts what it draws
    // into a circle.
    Item {
        width: parent.width
        height: avatar.height
        visible: avatar.ready

        Avatar {
            id: avatar

            anchors.horizontalCenter: parent.horizontalCenter
            source: root.details.avatarUrl || ""
            size: Theme.itemSizeHuge * Math.min(FontScale.factor, 1.5)
        }

        // On the circle's edge, low on the right, as on the small pictures.
        StatusDot {
            size: avatar.width * 0.2
            x: avatar.x + avatar.width * 0.78
            y: avatar.y + avatar.height * 0.78
            status: root.details.bot !== true ? root.status : ""
        }
    }

    DetailItem {
        label: qsTr("Status")
        value: {
            switch (root.status) {
            case "online": return qsTr("Online")
            case "away": return qsTr("Away")
            case "dnd": return qsTr("Do Not Disturb")
            case "offline": return qsTr("Offline")
            }
            return ""
        }
        visible: value.length > 0 && root.details.bot !== true
    }

    DetailItem {
        label: qsTr("Username")
        value: "@" + root.details.username
        visible: !!root.details.username
    }

    DetailItem {
        label: qsTr("Full name")
        value: root.details.fullName || ""
        visible: !!root.details.fullName
    }

    DetailItem {
        label: qsTr("Nickname")
        value: root.details.nickname || ""
        visible: !!root.details.nickname
    }

    DetailItem {
        label: qsTr("Position")
        value: root.details.position || ""
        visible: !!root.details.position
    }

    DetailItem {
        label: qsTr("Local time")
        value: root.localTime
        visible: root.localTime.length > 0
    }

    DetailItem {
        label: qsTr("Account")
        value: qsTr("Bot")
        visible: root.details.bot === true
    }
}
