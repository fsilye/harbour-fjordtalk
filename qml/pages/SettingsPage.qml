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

    property string optionAfterLogin

    function draftsText(state) {
        switch (state) {
        case "synced":
            return qsTr("Drafts are synced with Mattermost in the web browser and the desktop app. Those save a draft when you leave the channel, not while you write.")
        case "off":
            return qsTr("Drafts stay on this phone: syncing is turned off in your Mattermost settings (Advanced, in the web browser or desktop app).")
        case "unsupported":
            return qsTr("Drafts stay on this phone: the server does not allow synced drafts.")
        case "failed":
            return qsTr("Drafts could not be synced: %1").arg(drafts.errorText)
        default:
            return qsTr("Checking whether drafts are synced...")
        }
    }

    function nextcloudStateText(state) {
        switch (state) {
        case "working": return qsTr("Now: working hours")
        case "off": return qsTr("Now: outside working hours")
        case "absent": return qsTr("Now: absent")
        case "nohours": return qsTr("No working hours are set in Nextcloud.")
        default: return ""
        }
    }

    function meetingStateText(state) {
        switch (state) {
        case "meeting":
            return qsTr("Now: in a meeting until %1")
                   .arg(meetingStatus.until.toLocaleTimeString(Qt.locale(), Locale.ShortFormat))
        case "free": return qsTr("Now: no meeting")
        case "nocalendars": return qsTr("No calendar is chosen. Turn on at least one below.")
        default: return qsTr("Not checked yet")
        }
    }

    // option: "nextcloudStatus", "meetingStatus" or "nextcloudFiles". Without a login, the
    // login comes first and then turns it on.
    function toggleNextcloud(option) {
        if (nextcloud.loggedIn) {
            settings[option] = !settings[option]
            return
        }
        optionAfterLogin = option
        pageStack.push(Qt.resolvedUrl("NextcloudLoginPage.qml"))
    }

    function loadCalendars() {
        if (settings.meetingStatus && nextcloud.loggedIn)
            nextcloudCalendars.load()
    }

    objectName: "settingsPage" // harbour-fjordtalk.qml waits for it to close
    allowedOrientations: Orientation.All
    Component.onCompleted: {
        loadCalendars()
        drafts.check()
    }

    Connections {
        target: nextcloud
        onLoginFinished: {
            if (page.optionAfterLogin.length > 0)
                settings[page.optionAfterLogin] = true
            page.optionAfterLogin = ""
            page.loadCalendars()
        }
    }

    Connections {
        target: settings
        onMeetingStatusChanged: page.loadCalendars()
    }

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

            ParagraphLabel {
                text: page.draftsText(drafts.state)
                font.pixelSize: Theme.fontSizeSmall
                visible: session.loggedIn
            }

            SectionHeader {
                text: qsTr("Nextcloud")
            }

            TextSwitch {
                text: qsTr("Status from Nextcloud")
                description: qsTr("Set your status by the working hours and absence in Nextcloud (Personal settings → Availability), checked every 5 minutes. Outside working hours Online becomes Away, and Online again when work starts. While you are absent the custom status is Vacation. Do Not Disturb, Offline, Out sick and your own custom status are never replaced.")
                checked: settings.nextcloudStatus && nextcloud.loggedIn
                automaticCheck: false
                onClicked: page.toggleNextcloud("nextcloudStatus")
            }

            ParagraphLabel {
                text: page.nextcloudStateText(nextcloudStatus.state)
                font.pixelSize: Theme.fontSizeSmall
                visible: settings.nextcloudStatus && nextcloud.loggedIn && text.length > 0
            }

            TextSwitch {
                text: qsTr("In a meeting from Nextcloud calendar")
                description: qsTr("Set your custom status to In a meeting while you have a meeting in the Nextcloud calendars you choose below, checked every 5 minutes. It disappears when the meeting ends, and In office or Home Office comes back. All-day events, cancelled events, events marked as free and invitations you declined do not count. Vacation, Out sick and your own custom status are never replaced. Only the times of the meetings are used: titles and participants are not saved or shown to others.")
                checked: settings.meetingStatus && nextcloud.loggedIn
                automaticCheck: false
                onClicked: page.toggleNextcloud("meetingStatus")
            }

            Column {
                width: parent.width
                visible: settings.meetingStatus && nextcloud.loggedIn

                ParagraphLabel {
                    text: page.meetingStateText(meetingStatus.state)
                    font.pixelSize: Theme.fontSizeSmall
                }

                ParagraphLabel {
                    text: qsTr("Your custom status is kept: %1. Clear it in About me to show In a meeting.")
                          .arg(customStatus.text)
                    font.pixelSize: Theme.fontSizeSmall
                    visible: customStatus.meetingBlocked
                }

                Button {
                    anchors.horizontalCenter: parent.horizontalCenter
                    preferredWidth: Theme.buttonWidthLarge
                    text: qsTr("Check now")
                    onClicked: meetingStatus.check()
                }

                ParagraphLabel {
                    text: qsTr("Calendars that count as meetings:")
                    font.pixelSize: Theme.fontSizeSmall
                    color: Theme.secondaryHighlightColor
                }

                BusyIndicator {
                    anchors.horizontalCenter: parent.horizontalCenter
                    size: BusyIndicatorSize.Small
                    running: nextcloudCalendars.busy && nextcloudCalendars.count === 0
                    visible: running
                }

                Repeater {
                    model: nextcloudCalendars

                    TextSwitch {
                        text: model.name
                        checked: model.chosen
                        automaticCheck: false
                        onClicked: nextcloudCalendars.toggle(model.calendarId)
                    }
                }
            }

            TextSwitch {
                text: qsTr("Share files from Nextcloud")
                description: qsTr("Adds Share from Nextcloud to the menu below the text box in the chats on %1: choose a file or folder in your Nextcloud and send a link to it. This is set for each Mattermost server; change servers to set it for another one.")
                             .arg(session.accountSiteName)
                checked: settings.nextcloudFiles && nextcloud.loggedIn
                automaticCheck: false
                visible: session.loggedIn
                onClicked: page.toggleNextcloud("nextcloudFiles")
            }

            ParagraphLabel {
                text: qsTr("Your status is set on %1 and shows in all Mattermost apps you use there. FjordTalk must be running, but can be in the background.")
                      .arg(serverStatuses.serverNames)
                font.pixelSize: Theme.fontSizeSmall
                visible: nextcloud.loggedIn && session.loggedIn
                         && (settings.nextcloudStatus || settings.meetingStatus)
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: nextcloud.loggedIn ? serverStatuses.errorText : ""
            }

            ParagraphLabel {
                text: qsTr("Logged in as %1 on %2").arg(nextcloud.userId).arg(nextcloud.server)
                font.pixelSize: Theme.fontSizeSmall
                visible: nextcloud.loggedIn
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: nextcloud.errorText || nextcloudStatus.errorText
                      || meetingStatus.errorText || nextcloudCalendars.errorText
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                preferredWidth: Theme.buttonWidthLarge
                text: qsTr("Log out of Nextcloud")
                visible: nextcloud.loggedIn
                onClicked: nextcloud.logout()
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
