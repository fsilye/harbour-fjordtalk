// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The user's settings (AppSettings, "settings"), opened from the pulley
// menu of the Teams page. A change that adds or removes a page (Unified
// Unreads) takes effect when the user leaves this page.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    objectName: "settingsPage" // harbour-fjordtalk.qml waits for it to close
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
                text: qsTr("Unified Unreads")
            }

            TextSwitch {
                text: qsTr("Unified Unreads")
                description: qsTr("One page with the unread messages of all your servers, sorted into public channels, private channels and direct messages. It is placed to the left of Teams: swipe back to reach it.")
                checked: settings.unifiedUnreads
                automaticCheck: false
                onClicked: settings.unifiedUnreads = !settings.unifiedUnreads
            }

            SectionHeader {
                text: qsTr("Writing messages")
            }

            TextSwitch {
                text: qsTr("Rich text editor")
                description: qsTr("Format messages as you write them: headings, bold, italic, links and lists, with buttons on top of the text box. Can also be switched in the menu below the text box in a chat.")
                checked: settings.richTextEditor
                automaticCheck: false
                onClicked: settings.richTextEditor = !settings.richTextEditor
            }
        }

        VerticalScrollDecorator {}
    }
}
