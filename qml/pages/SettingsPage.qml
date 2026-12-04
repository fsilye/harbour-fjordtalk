// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The user's settings (AppSettings, "settings"), opened from the pulley
// menus. Changes take effect at once.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    allowedOrientations: Orientation.All

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column

            width: parent.width

            PageHeader {
                title: qsTr("Settings")
            }

            SectionHeader {
                text: qsTr("Unreads")
            }

            TextSwitch {
                text: qsTr("Activate Unified Unreads")
                description: qsTr("Show the unread messages of all your servers on one page, sorted into public channels, private channels and direct messages. Swipe back from Teams to reach it.")
                checked: settings.unifiedUnreads
                automaticCheck: false
                onClicked: settings.unifiedUnreads = !settings.unifiedUnreads
            }
        }

        VerticalScrollDecorator {}
    }
}
