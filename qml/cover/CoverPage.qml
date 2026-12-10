// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The cover: the app logo as a faint background, and up to four pages,
// each turned on or off in Settings:
//   "unreads"  - the unread messages of all servers (unifiedUnreads);
//                the open button leads to Unified Unreads.
//   "mention"  - the latest message that mentions the user (latestMention);
//                the open button leads to it in its chat.
//   "everyone" - the latest @all, @here or @channel (latestAllMention),
//                likewise.
//   "keywords" - the latest message with one of the user's keywords
//                (latestKeywordMention), likewise.
// While the app is locked (appLock) only "unreads" is shown.
// The cover actions: open what the page shows, and (the arrow) go to the
// next page. Without pages, or when not logged in, the cover shows the
// app's name and server.
//
// Tapping the cover itself only brings the app to the front, where the user
// left it. Never navigate because the app became active: that looks the same
// as coming back from another app, such as the camera.
// While on Home the cover reloads every RefreshSeconds.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

CoverBackground {
    id: cover

    // The open button: bring the app to the front (harbour-fjordtalk.qml).
    signal activationRequested()
    // The open button while showing the unread messages.
    signal unreadsRequested()

    readonly property int refreshSeconds: 120
    readonly property var pages: {
        var list = []
        if (!session.loggedIn)
            return list
        if (settings.coverUnreads)
            list.push("unreads")
        if (appLock.locked)
            return list // who and what stay hidden
        if (settings.coverMentions)
            list.push("mention")
        if (settings.coverEveryone)
            list.push("everyone")
        if (settings.coverKeywords)
            list.push("keywords")
        return list
    }
    property int pageIndex
    readonly property string page: pages.length > 0 ? pages[pageIndex % pages.length] : ""
    // The unread messages as of the last finished reload (the model empties
    // while it reloads).
    property int unreadMessages
    property int unreadChats

    function refresh() {
        if (!session.loggedIn)
            return
        if (settings.coverUnreads)
            unifiedUnreads.reload()
        if (settings.coverMentions)
            latestMention.reload()
        if (settings.coverEveryone)
            latestAllMention.reload()
        if (settings.coverKeywords)
            latestKeywordMention.reload()
    }

    function takeUnreads() {
        if (unifiedUnreads.busy)
            return
        unreadMessages = unifiedUnreads.unreadMessages
        unreadChats = unifiedUnreads.count
    }

    function showNextPage() {
        pageIndex = (pageIndex + 1) % pages.length
    }

    function openShownPage() {
        activationRequested()
        if (page === "unreads" && unreadChats > 0)
            unreadsRequested()
        else if (page === "mention")
            latestMention.requestOpen()
        else if (page === "everyone")
            latestAllMention.requestOpen()
        else if (page === "keywords")
            latestKeywordMention.requestOpen()
    }

    onStatusChanged: {
        if (status === Cover.Active)
            refresh()
    }
    onPagesChanged: pageIndex = 0

    Image {
        anchors.centerIn: parent
        width: parent.width * 1.1
        height: width
        source: "../images/logo.png"
        sourceSize.width: width
        sourceSize.height: height
        opacity: 0.15
    }

    // Which page is shown, as dots.
    Row {
        anchors.top: parent.top
        anchors.topMargin: Theme.paddingLarge
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: Theme.paddingSmall
        visible: cover.pages.length > 1

        Repeater {
            model: cover.pages.length

            Rectangle {
                width: Theme.paddingSmall
                height: width
                radius: width / 2
                color: index === cover.pageIndex % cover.pages.length ? Theme.highlightColor
                                                                       : Theme.secondaryColor
            }
        }
    }

    // No pages: the name of the app and the server.
    Column {
        width: parent.width - 2 * Theme.paddingLarge
        anchors.centerIn: parent
        spacing: Theme.paddingMedium
        visible: cover.page === ""

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: "FjordTalk"
            color: Theme.highlightColor
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: session.loggedIn ? session.accountSiteName : qsTr("Not logged in")
            truncationMode: TruncationMode.Fade
            color: Theme.secondaryColor
            font.pixelSize: Theme.fontSizeSmall
        }
    }

    // Unread messages on all servers.
    Column {
        width: parent.width - 2 * Theme.paddingLarge
        anchors.centerIn: parent
        anchors.verticalCenterOffset: -Theme.paddingLarge
        visible: cover.page === "unreads"

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: cover.unreadMessages
            color: Theme.highlightColor
            font.pixelSize: Theme.fontSizeHuge
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("unread messages", "", cover.unreadMessages)
            wrapMode: Text.Wrap
            color: Theme.primaryColor
            font.pixelSize: Theme.fontSizeSmall
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: cover.unreadChats > 0 ? qsTr("in %n chat(s)", "", cover.unreadChats)
                                        : qsTr("All servers")
            truncationMode: TruncationMode.Fade
            color: Theme.secondaryColor
            font.pixelSize: Theme.fontSizeExtraSmall
        }
    }

    CoverMention {
        visible: cover.page === "mention"
        title: qsTr("Mentions you")
        emptyText: qsTr("No mentions")
        mention: latestMention
    }

    CoverMention {
        visible: cover.page === "everyone"
        title: latestAllMention.found ? latestAllMention.match : "@all · @here · @channel"
        emptyText: qsTr("No @all, @here or @channel")
        mention: latestAllMention
    }

    CoverMention {
        visible: cover.page === "keywords"
        title: latestKeywordMention.found ? qsTr("Keyword: %1").arg(latestKeywordMention.match)
                                          : qsTr("Keywords")
        emptyText: qsTr("No keyword mentions")
        mention: latestKeywordMention
    }

    CoverActionList {
        enabled: cover.pages.length === 1

        CoverAction {
            iconSource: "image://theme/icon-cover-message"
            onTriggered: cover.openShownPage()
        }
    }

    CoverActionList {
        enabled: cover.pages.length > 1

        CoverAction {
            iconSource: "image://theme/icon-cover-message"
            onTriggered: cover.openShownPage()
        }

        CoverAction {
            iconSource: "image://theme/icon-cover-next"
            onTriggered: cover.showNextPage()
        }
    }

    Timer {
        interval: cover.refreshSeconds * 1000
        repeat: true
        running: cover.status === Cover.Active
        onTriggered: cover.refresh()
    }

    Connections {
        target: unifiedUnreads
        onBusyChanged: cover.takeUnreads()
        onCountChanged: cover.takeUnreads()
    }
}
