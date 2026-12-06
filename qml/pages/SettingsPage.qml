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

    function nextcloudStateText(state) {
        switch (state) {
        case "working": return qsTr("Now: working hours")
        case "off": return qsTr("Now: outside working hours")
        case "absent": return qsTr("Now: absent")
        case "nohours": return qsTr("No working hours are set in Nextcloud.")
        default: return ""
        }
    }

    // Logging in turns it on (main.cpp).
    function toggleNextcloudStatus() {
        if (nextcloud.loggedIn)
            settings.nextcloudStatus = !settings.nextcloudStatus
        else
            pageStack.push(Qt.resolvedUrl("NextcloudLoginPage.qml"))
    }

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

            SectionHeader {
                text: qsTr("Status")
            }

            TextSwitch {
                text: qsTr("Status from Nextcloud")
                description: qsTr("Set your status by the working hours and absence in Nextcloud (Personal settings → Availability), checked every 5 minutes. Outside working hours Online becomes Away, and Online again when work starts. While you are absent the custom status is Vacation. Do Not Disturb, Offline, Out sick and your own custom status are never replaced.")
                checked: settings.nextcloudStatus && nextcloud.loggedIn
                automaticCheck: false
                onClicked: page.toggleNextcloudStatus()
            }

            ParagraphLabel {
                text: qsTr("Logged in as %1 on %2").arg(nextcloud.userId).arg(nextcloud.server)
                font.pixelSize: Theme.fontSizeSmall
                visible: nextcloud.loggedIn
            }

            ParagraphLabel {
                text: page.nextcloudStateText(nextcloudStatus.state)
                font.pixelSize: Theme.fontSizeSmall
                visible: settings.nextcloudStatus && nextcloud.loggedIn && text.length > 0
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: nextcloud.errorText.length > 0 ? nextcloud.errorText
                                                     : nextcloudStatus.errorText
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                preferredWidth: Theme.buttonWidthLarge
                text: qsTr("Log out of Nextcloud")
                visible: nextcloud.loggedIn
                onClicked: nextcloud.logout()
            }

            TextSwitch {
                text: qsTr("Custom status by location")
                description: qsTr("Automatically set your custom status to In office or Home Office when the phone is within 100 metres of your work place or home, checked every 5 minutes with GPS. Pin the places in About me. Out sick, Vacation and your own custom status are never replaced. Location must be turned on in Sailfish OS (Settings → Location).")
                checked: settings.geoStatus
                automaticCheck: false
                onClicked: settings.geoStatus = !settings.geoStatus
            }

            SectionHeader {
                text: qsTr("Cover")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("The pages shown on the app's cover on Home. Tap the arrow on the cover to go to the next page, and the message button to open what it shows. Tapping the cover itself takes you back to where you were.")
                wrapMode: Text.Wrap
                color: Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeSmall
            }

            TextSwitch {
                text: qsTr("Unread messages")
                description: qsTr("The number of unread messages on all your servers. Opens Unified Unreads.")
                checked: settings.coverUnreads
                automaticCheck: false
                onClicked: settings.coverUnreads = !settings.coverUnreads
            }

            TextSwitch {
                text: qsTr("Latest mention of you")
                description: qsTr("Who mentioned you, where, and the first words. Opens the message.")
                checked: settings.coverMentions
                automaticCheck: false
                onClicked: settings.coverMentions = !settings.coverMentions
            }

            TextSwitch {
                text: qsTr("Latest @all, @here or @channel")
                description: qsTr("The latest message to @all, @here or @channel in your most active chats. Opens the message.")
                checked: settings.coverEveryone
                automaticCheck: false
                onClicked: settings.coverEveryone = !settings.coverEveryone
            }

            TextSwitch {
                text: qsTr("Keywords")
                description: qsTr("The latest message with one of the keywords you follow (set in Mattermost under Settings → Notifications → Keywords that trigger notifications). Opens the message.")
                checked: settings.coverKeywords
                automaticCheck: false
                onClicked: settings.coverKeywords = !settings.coverKeywords
            }
        }

        VerticalScrollDecorator {}
    }
}
