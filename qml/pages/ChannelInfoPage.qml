// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Information about a channel (type, members, created, purpose, header) or,
// for a direct message, about the other user (PersonDetails, with their
// local time). A channel or group message also lists all its members with
// their profile pictures, under the headings Administrators and Members
// (channelMembers); tapping one opens UserProfilePage. A direct or group
// message (a direct chat with more than two people) also lists its Shared
// files (channelFiles) after the members: the newest 5, with "Show more" at
// the bottom for 10 more at a time; an icon per kind of file - tapping one
// shows its message in the chat. A group message has a push-up menu at the
// bottom to convert it
// to a private channel (ConvertToChannelDialog, channelConversion). A public
// or private channel other than the team's default one has "Leave channel"
// in the push-up menu (channelActions); then it goes back to the chat list.
// Attached to the right of ChatPage, so it is reached by swiping left in
// the chat.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string channelId
    property string channelName
    property string channelType
    property string teamId

    readonly property bool isDirect: channelType === "D"
    readonly property bool isGroup: channelType === "G"
    readonly property int filesShownFirst: 5
    readonly property int filesShownMore: 10
    property int filesShown: filesShownFirst
    property bool leaving
    readonly property bool leavable: channelsModel.count >= 0 && channelsModel.leavable(channelId)
    readonly property var details: channelInfo.details
    readonly property bool hasFiles: isGroup || isDirect
    property date now: new Date()

    function typeText(type) {
        switch (type) {
        case "O": return qsTr("Public channel")
        case "P": return qsTr("Private channel")
        case "G": return qsTr("Group message")
        default: return qsTr("Direct message")
        }
    }

    // Back to the chat, at the message the file came with.
    function showFileMessage(postId, postAt) {
        var chat = pageStack.previousPage(page)
        if (!chat || chat.showMessage === undefined)
            return
        chat.showMessage(postId, postAt)
        pageStack.navigateBack()
    }

    function askToConvert() {
        channelConversion.clear()
        pageStack.push(Qt.resolvedUrl("ConvertToChannelDialog.qml"),
                       { channelId: channelId, channelName: channelName })
    }

    // The chat is a private channel now: back to the chat list, loaded
    // again (or to the page before the chat when it was opened elsewhere).
    function leaveConverted(teamId, name) {
        backToList()
        Notices.show(qsTr("%1 is now a private channel").arg(name), Notice.Short)
    }

    function backToList() {
        pageStack.completeAnimation()
        var list = pageStack.find(function(p) { return p.objectName === "channelsPage" })
        if (list) {
            pageStack.pop(list)
            channelsModel.load(list.teamId)
        } else {
            pageStack.pop(pageStack.previousPage(pageStack.previousPage(page)))
        }
    }

    function leave() {
        Remorse.popupAction(page, qsTr("Leaving %1").arg(channelName), function() {
            leaving = true
            channelActions.leave(channelId, channelName)
        })
    }

    allowedOrientations: Orientation.All
    onStatusChanged: {
        if (status !== PageStatus.Activating)
            return
        channelInfo.load(channelId)
        if (isDirect)
            channelMembers.clear()
        else
            channelMembers.load(channelId)
        filesShown = filesShownFirst
        if (hasFiles)
            channelFiles.load(channelId)
        else
            channelFiles.clear()
    }

    SilicaListView {
        id: listView

        anchors.fill: parent
        model: page.isDirect ? null : channelMembers

        header: Column {
            id: column

            width: listView.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: page.channelName
                description: page.typeText(page.channelType)
            }

            Avatar {
                anchors.horizontalCenter: parent.horizontalCenter
                source: page.details.avatarUrl || ""
                size: Theme.itemSizeHuge * Math.min(FontScale.factor, 1.5)
                visible: !page.isDirect
            }

            PersonDetails {
                width: parent.width
                details: page.details
                status: page.isDirect && !!page.details.userId && userStatuses.revision >= 0
                        ? userStatuses.track(page.details.userId) : ""
                localTime: page.now ? userProfile.localTime(page.details.timeZone || "") : ""
                visible: page.isDirect
            }

            DetailItem {
                label: qsTr("Members")
                value: page.details.memberCount !== undefined ? page.details.memberCount : ""
                visible: !page.isDirect && page.details.memberCount !== undefined
            }

            DetailItem {
                label: qsTr("Created")
                value: page.details.createdAt
                       ? Qt.formatDate(page.details.createdAt, Qt.DefaultLocaleLongDate) : ""
                visible: !page.isDirect && !!page.details.createdAt
            }

            SectionHeader {
                text: qsTr("Purpose")
                visible: purposeLabel.visible
            }

            ParagraphLabel {
                id: purposeLabel

                text: page.details.purposeHtml || ""
                textFormat: Text.StyledText
                linkColor: Theme.highlightColor
                visible: text.length > 0
                onLinkActivated: Qt.openUrlExternally(link)
            }

            SectionHeader {
                text: qsTr("Header")
                visible: headerLabel.visible
            }

            ParagraphLabel {
                id: headerLabel

                text: page.details.headerHtml || ""
                textFormat: Text.StyledText
                linkColor: Theme.highlightColor
                visible: text.length > 0
                onLinkActivated: Qt.openUrlExternally(link)
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: channelConversion.errorText.length > 0 ? channelConversion.errorText
                                                              : channelInfo.errorText
            }
        }

        section {
            property: "section"
            delegate: SectionHeader {
                text: section
            }
        }

        delegate: MemberDelegate {
            username: model.username
            fullName: model.fullName
            avatarUrl: model.avatarUrl
            status: userStatuses.revision >= 0 ? userStatuses.track(model.userId) : ""
            onClicked: pageStack.push(Qt.resolvedUrl("UserProfilePage.qml"),
                                      { userId: model.userId, teamId: page.teamId })
        }

        // After the members: the shared files of a group or direct message, the newest
        // filesShownFirst at first, filesShownMore more per "Show more".
        footer: Column {
            width: listView.width

            SectionHeader {
                text: qsTr("Shared files")
                visible: page.hasFiles
            }

            Repeater {
                model: page.hasFiles ? channelFiles : null

                FileDelegate {
                    width: parent.width
                    name: model.name
                    kind: model.kind
                    detail: model.author
                    createdAt: model.createdAt
                    visible: index < page.filesShown
                    onClicked: page.showFileMessage(model.postId, model.postAt)
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: channelFiles.busy ? qsTr("Looking for files...")
                                        : qsTr("No files shared yet")
                color: Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeSmall
                visible: page.hasFiles && channelFiles.count === 0
            }

            BackgroundItem {
                width: parent.width
                visible: page.hasFiles && channelFiles.count > page.filesShown
                onClicked: page.filesShown += page.filesShownMore

                Label {
                    anchors.centerIn: parent
                    text: qsTr("Show more")
                    color: parent.highlighted ? Theme.highlightColor : Theme.primaryColor
                }
            }

            Item {
                width: parent.width
                height: Theme.paddingLarge
            }
        }

        PushUpMenu {
            visible: page.isGroup || page.leavable
            busy: channelConversion.busy || channelActions.busy

            MenuItem {
                text: qsTr("Convert to private channel")
                visible: page.isGroup
                onClicked: page.askToConvert()
            }

            MenuItem {
                text: qsTr("Leave channel")
                visible: page.leavable
                onClicked: page.leave()
            }
        }

        VerticalScrollDecorator {}
    }

    // The other user's local time, kept current while the page is shown.
    Timer {
        interval: 30000
        repeat: true
        running: page.isDirect && page.status === PageStatus.Active && Qt.application.active
        onTriggered: page.now = new Date()
    }

    Connections {
        target: channelConversion
        onConverted: page.leaveConverted(teamId, displayName)
    }

    Connections {
        target: channelActions
        onLeft: if (page.leaving && channelId === page.channelId) page.backToList()
        onFailed: {
            if (page.leaving)
                Notices.show(message, Notice.Long)
            page.leaving = false
        }
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: channelInfo.busy || (channelMembers.busy && listView.count === 0 && !page.isDirect)
    }
}
