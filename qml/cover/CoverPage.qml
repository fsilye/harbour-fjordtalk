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
// During a call (calls.current, 0.49, mockup K5) the cover shows only the
// call: how long it has lasted, the chat, who speaks, whether the user is
// muted, with Mute and Leave as cover actions.
//
// A ringing call (calls.incoming, 0.52) takes the cover: who calls, with
// Decline and Answer as cover actions. Answering joins the call where the
// app is, and the cover then shows the call. While the app is locked the
// caller's name is not shown. Calls going on in the user's chats are a
// green line at the top of the other pages.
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
    readonly property var call: calls.current
    readonly property var incoming: calls.incoming
    readonly property bool incomingShown: incoming.channelId !== undefined && call.active !== true
    // The pages give way to the call or to the ringing.
    readonly property bool callShown: call.active === true || incomingShown
    readonly property int ongoingCount: calls.revision >= 0 ? calls.ongoing().length : 0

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
        visible: !cover.callShown && cover.pages.length > 1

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
        visible: !cover.callShown && cover.page === ""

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
        visible: !cover.callShown && cover.page === "unreads"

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
        visible: !cover.callShown && cover.page === "mention"
        title: qsTr("Mentions you")
        emptyText: qsTr("No mentions")
        mention: latestMention
    }

    CoverMention {
        visible: !cover.callShown && cover.page === "everyone"
        title: latestAllMention.found ? latestAllMention.match : "@all · @here · @channel"
        emptyText: qsTr("No @all, @here or @channel")
        mention: latestAllMention
    }

    CoverMention {
        visible: !cover.callShown && cover.page === "keywords"
        title: latestKeywordMention.found ? qsTr("Keyword: %1").arg(latestKeywordMention.match)
                                          : qsTr("Keywords")
        emptyText: qsTr("No keyword mentions")
        mention: latestKeywordMention
    }

    // Calls going on in the user's chats.
    Row {
        anchors.top: parent.top
        anchors.topMargin: Theme.paddingLarge * 2
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: Theme.paddingSmall
        visible: !cover.callShown && cover.ongoingCount > 0 && session.loggedIn

        Image {
            anchors.verticalCenter: parent.verticalCenter
            width: Theme.iconSizeExtraSmall
            height: width
            sourceSize.width: width
            sourceSize.height: height
            source: "image://theme/icon-m-call?#5fd38a"
        }
        Label {
            text: qsTr("%n call(s) going on", "", cover.ongoingCount)
            color: "#5fd38a"
            font.pixelSize: Theme.fontSizeExtraSmall
        }
    }

    // A ringing call.
    Column {
        width: parent.width - 2 * Theme.paddingLarge
        anchors.centerIn: parent
        anchors.verticalCenterOffset: -Theme.paddingLarge
        spacing: Theme.paddingSmall
        visible: cover.incomingShown

        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            width: Theme.iconSizeLarge
            height: width
            sourceSize.width: width
            sourceSize.height: height
            source: "image://theme/icon-m-call?#5fd38a"

            SequentialAnimation on scale {
                running: cover.incomingShown && cover.status === Cover.Active
                loops: Animation.Infinite
                NumberAnimation { from: 1; to: 1.15; duration: 500 }
                NumberAnimation { from: 1.15; to: 1; duration: 500 }
            }
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Incoming call")
            color: "#5fd38a"
            font.pixelSize: Theme.fontSizeSmall
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: appLock.locked ? "" : (cover.incoming.callerName || "")
            truncationMode: TruncationMode.Fade
            color: Theme.highlightColor
            visible: text.length > 0
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: !appLock.locked && cover.incoming.channelType === "G"
                  ? (cover.incoming.channelName || "") : ""
            truncationMode: TruncationMode.Fade
            color: Theme.secondaryColor
            font.pixelSize: Theme.fontSizeExtraSmall
            visible: text.length > 0
        }
    }

    // The call (mockup K5).
    Column {
        width: parent.width - 2 * Theme.paddingLarge
        anchors.centerIn: parent
        spacing: Theme.paddingSmall
        visible: cover.call.active === true

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: {
                var s = cover.call.seconds || 0
                var m = Math.floor(s / 60)
                var r = s % 60
                return cover.call.inCall ? m + ":" + (r < 10 ? "0" : "") + r : "…"
            }
            color: "#5fd38a"
            font.pixelSize: Theme.fontSizeHuge
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: cover.call.channelName || ""
            truncationMode: TruncationMode.Fade
            color: Theme.highlightColor
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: cover.call.speakingText || ""
            truncationMode: TruncationMode.Fade
            color: Theme.secondaryColor
            font.pixelSize: Theme.fontSizeExtraSmall
            visible: text.length > 0
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("You are muted")
            truncationMode: TruncationMode.Fade
            color: Theme.secondaryHighlightColor
            font.pixelSize: Theme.fontSizeExtraSmall
            visible: cover.call.muted === true && cover.call.inCall === true
        }
    }

    CoverActionList {
        enabled: cover.incomingShown

        CoverAction {
            iconSource: "image://theme/icon-cover-reject"
            onTriggered: calls.declineIncoming()
        }

        CoverAction {
            iconSource: "image://theme/icon-cover-answer"
            onTriggered: calls.answerIncoming()
        }
    }

    CoverActionList {
        enabled: cover.call.active === true

        CoverAction {
            iconSource: cover.call.muted ? "image://theme/icon-cover-unmute"
                                         : "image://theme/icon-cover-mute"
            onTriggered: calls.setMuted(!cover.call.muted)
        }

        CoverAction {
            iconSource: "image://theme/icon-cover-hangup"
            onTriggered: calls.leave()
        }
    }

    CoverActionList {
        enabled: !cover.callShown && cover.pages.length === 1

        CoverAction {
            iconSource: "image://theme/icon-cover-message"
            onTriggered: cover.openShownPage()
        }
    }

    CoverActionList {
        enabled: !cover.callShown && cover.pages.length > 1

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
