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
    // The app lock's timeouts in seconds, as in the Lock menu.
    readonly property var lockTimes: [0, 60, 300, 900, 3600]

    // A description with what goes on now on a line of its own.
    function withState(description, state) {
        return state.length > 0 ? description + "\n" + state : description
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

    function openPinCode(mode) {
        pageStack.push(Qt.resolvedUrl("PinCodePage.qml"), { mode: mode })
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
                description: qsTr("One page with the unread messages of all your servers. Swipe back from Teams to see it.")
                checked: settings.unifiedUnreads
                automaticCheck: false
                onClicked: settings.unifiedUnreads = !settings.unifiedUnreads
            }

            SectionHeader {
                text: qsTr("Notifications")
            }

            TextSwitch {
                text: qsTr("Notifications")
                description: qsTr("From all your servers, while FjordTalk is running. Not from muted chats or on Do Not Disturb.")
                checked: settings.notifications
                automaticCheck: false
                onClicked: settings.notifications = !settings.notifications
            }

            // What belongs to Notifications, indented.
            Column {
                x: Theme.paddingLarge
                width: parent.width - x
                visible: settings.notifications

                TextSwitch {
                    width: parent.width
                    text: qsTr("Direct messages")
                    description: qsTr("Also group messages.")
                    checked: settings.notifyDirect
                    automaticCheck: false
                    onClicked: settings.notifyDirect = !settings.notifyDirect
                }

                TextSwitch {
                    width: parent.width
                    text: qsTr("Mentions of you")
                    checked: settings.notifyMentions
                    automaticCheck: false
                    onClicked: settings.notifyMentions = !settings.notifyMentions
                }

                TextSwitch {
                    width: parent.width
                    text: qsTr("@all, @here and @channel")
                    checked: settings.notifyEveryone
                    automaticCheck: false
                    onClicked: settings.notifyEveryone = !settings.notifyEveryone
                }

                TextSwitch {
                    width: parent.width
                    text: qsTr("Keywords")
                    description: qsTr("The keywords you follow in Mattermost.")
                    checked: settings.notifyKeywords
                    automaticCheck: false
                    onClicked: settings.notifyKeywords = !settings.notifyKeywords
                }

                TextSwitch {
                    width: parent.width
                    text: qsTr("As set in Mattermost")
                    description: qsTr("Follow your mobile push notification settings in Mattermost: also every message in chats set to all new messages, and replies in threads you follow. Nothing where Mattermost is set to send none.")
                    checked: settings.notifyFromServer
                    automaticCheck: false
                    onClicked: settings.notifyFromServer = !settings.notifyFromServer
                }

                TextSwitch {
                    width: parent.width
                    text: qsTr("Show the text")
                    description: qsTr("Off: only who wrote, not what.")
                    checked: settings.notificationText
                    automaticCheck: false
                    onClicked: settings.notificationText = !settings.notificationText
                }
            }

            SectionHeader {
                text: qsTr("App lock")
            }

            TextSwitch {
                text: qsTr("Lock with PIN code")
                description: qsTr("FjordTalk asks for the PIN code when it starts and when you come back to it. While locked, the cover shows only the unread messages.")
                checked: appLock.enabled
                automaticCheck: false
                onClicked: page.openPinCode(appLock.enabled ? "off" : "on")
            }

            // What belongs to the app lock, indented.
            Column {
                x: Theme.paddingLarge
                width: parent.width - x
                spacing: Theme.paddingMedium
                visible: appLock.enabled

                ComboBox {
                    id: lockTimeBox

                    width: parent.width
                    label: qsTr("Lock")
                    currentIndex: page.lockTimes.indexOf(appLock.timeout)

                    menu: ContextMenu {
                        Repeater {
                            model: [qsTr("At once"), qsTr("After 1 minute"), qsTr("After 5 minutes"),
                                    qsTr("After 15 minutes"), qsTr("After 1 hour")]

                            MenuItem {
                                text: modelData
                                onClicked: appLock.timeout = page.lockTimes[index]
                            }
                        }
                    }
                }

                Button {
                    anchors.horizontalCenter: parent.horizontalCenter
                    preferredWidth: Theme.buttonWidthLarge
                    text: qsTr("Change PIN code")
                    onClicked: page.openPinCode("change")
                }
            }

            SectionHeader {
                text: qsTr("Writing")
            }

            TextSwitch {
                text: qsTr("Rich text editor")
                description: qsTr("Bold, italic, lists and links with buttons while you write. Off: a plain text box, where you write Markdown yourself.")
                checked: settings.richTextEditor
                automaticCheck: false
                onClicked: settings.richTextEditor = !settings.richTextEditor
            }

            SectionHeader {
                text: qsTr("Drafts")
                visible: session.loggedIn
            }

            // The user's own setting in Mattermost, for all their apps.
            TextSwitch {
                text: qsTr("Sync drafts")
                description: drafts.state === "unsupported"
                             ? qsTr("The server does not allow synced drafts. Drafts stay on this phone.")
                             : qsTr("The same drafts in Mattermost in the web browser and desktop app. Off: new drafts stay on this phone. Applies to %1.")
                               .arg(session.accountSiteName)
                checked: drafts.syncing
                automaticCheck: false
                enabled: drafts.state !== "unsupported" && !drafts.savingSetting
                visible: session.loggedIn
                onClicked: drafts.setSyncing(!drafts.syncing)
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: drafts.settingError.length > 0 ? drafts.settingError
                      : drafts.state === "failed"
                        ? qsTr("Drafts could not be synced: %1").arg(drafts.errorText) : ""
            }

            SectionHeader {
                text: qsTr("Cover")
            }

            Column {
                width: parent.width
                spacing: Theme.paddingLarge

                ParagraphLabel {
                    text: qsTr("Choose what the cover on Home shows. The arrow on the cover goes to the next page.")
                    color: Theme.secondaryHighlightColor
                    font.pixelSize: Theme.fontSizeSmall
                }

                TextSwitch {
                    text: qsTr("Unread messages")
                    description: qsTr("The number on all your servers.")
                    checked: settings.coverUnreads
                    automaticCheck: false
                    onClicked: settings.coverUnreads = !settings.coverUnreads
                }

                TextSwitch {
                    text: qsTr("Latest mention of you")
                    description: qsTr("Who, where and the first words.")
                    checked: settings.coverMentions
                    automaticCheck: false
                    onClicked: settings.coverMentions = !settings.coverMentions
                }

                TextSwitch {
                    text: qsTr("Latest @all, @here or @channel")
                    description: qsTr("From your most active chats.")
                    checked: settings.coverEveryone
                    automaticCheck: false
                    onClicked: settings.coverEveryone = !settings.coverEveryone
                }

                TextSwitch {
                    text: qsTr("Keywords")
                    description: qsTr("The latest message with a keyword you follow in Mattermost.")
                    checked: settings.coverKeywords
                    automaticCheck: false
                    onClicked: settings.coverKeywords = !settings.coverKeywords
                }
            }

            SectionHeader {
                text: qsTr("Nextcloud")
            }

            Column {
                width: parent.width
                spacing: Theme.paddingLarge

                ParagraphLabel {
                    text: nextcloud.loggedIn
                          ? qsTr("Logged in as %1 on %2").arg(nextcloud.userId).arg(nextcloud.server)
                          : qsTr("Turn on an option to log in to Nextcloud.")
                    color: Theme.secondaryHighlightColor
                    font.pixelSize: Theme.fontSizeSmall
                }

                ParagraphLabel {
                    text: qsTr("Your status is set on %1 and shows in all your Mattermost apps there. FjordTalk must be running.")
                          .arg(serverStatuses.serverNames)
                    color: Theme.secondaryHighlightColor
                    font.pixelSize: Theme.fontSizeSmall
                    visible: nextcloud.loggedIn && session.loggedIn
                             && (settings.nextcloudStatus || settings.meetingStatus)
                }

                ErrorLabel {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    text: nextcloud.errorText || nextcloudStatus.errorText
                          || meetingStatus.errorText || nextcloudCalendars.errorText
                }

                ErrorLabel {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    text: nextcloud.loggedIn ? serverStatuses.errorText : ""
                }

                TextSwitch {
                    text: qsTr("Status from Nextcloud")
                    description: page.withState(qsTr("Your status by working hours and absence in Nextcloud. Absence uses the OCS API and needs Nextcloud 28 or newer."),
                                                checked ? page.nextcloudStateText(nextcloudStatus.state) : "")
                    checked: settings.nextcloudStatus && nextcloud.loggedIn
                    automaticCheck: false
                    onClicked: page.toggleNextcloud("nextcloudStatus")
                }

                TextSwitch {
                    text: qsTr("In a meeting from Nextcloud calendar")
                    description: page.withState(qsTr("Shows In a meeting while you have a meeting in the calendars you choose. Uses CalDAV, not the OCS API."),
                                                checked ? page.meetingStateText(meetingStatus.state) : "")
                    checked: settings.meetingStatus && nextcloud.loggedIn
                    automaticCheck: false
                    onClicked: page.toggleNextcloud("meetingStatus")
                }

                // What belongs to In a meeting, indented.
                Column {
                    x: Theme.paddingLarge
                    width: parent.width - x
                    spacing: Theme.paddingSmall
                    visible: settings.meetingStatus && nextcloud.loggedIn

                    ParagraphLabel {
                        text: qsTr("Your custom status is kept: %1. Clear it in About me to show In a meeting.")
                              .arg(customStatus.text)
                        font.pixelSize: Theme.fontSizeSmall
                        visible: customStatus.meetingBlocked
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
                            width: parent.width
                            text: model.name
                            checked: model.chosen
                            automaticCheck: false
                            onClicked: nextcloudCalendars.toggle(model.calendarId)
                        }
                    }

                    Button {
                        anchors.horizontalCenter: parent.horizontalCenter
                        preferredWidth: Theme.buttonWidthLarge
                        text: qsTr("Check now")
                        onClicked: meetingStatus.check()
                    }
                }

                TextSwitch {
                    text: qsTr("Share files from Nextcloud")
                    description: qsTr("Send a link to a file from the chats on %1. Needs the OCS API and file sharing turned on in Nextcloud.")
                                 .arg(session.accountSiteName)
                    checked: settings.nextcloudFiles && nextcloud.loggedIn
                    automaticCheck: false
                    visible: session.loggedIn
                    onClicked: page.toggleNextcloud("nextcloudFiles")
                }

                // Always last.
                Button {
                    anchors.horizontalCenter: parent.horizontalCenter
                    preferredWidth: Theme.buttonWidthLarge
                    text: qsTr("Log out of Nextcloud")
                    visible: nextcloud.loggedIn
                    onClicked: nextcloud.logout()
                }
            }
        }

        VerticalScrollDecorator {}
    }
}
