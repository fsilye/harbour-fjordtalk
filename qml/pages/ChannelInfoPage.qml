// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Information about a channel (type, members, created, purpose, header) or,
// for a direct message, about the other user. A channel or group message
// also lists all its members with their profile pictures, under the
// headings Administrators and Members (channelMembers). Attached to the right of
// ChatPage, so it is reached by swiping left in the chat.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string channelId
    property string channelName
    property string channelType

    readonly property bool isDirect: channelType === "D"
    readonly property var details: channelInfo.details

    function typeText(type) {
        switch (type) {
        case "O": return qsTr("Public channel")
        case "P": return qsTr("Private channel")
        case "G": return qsTr("Group message")
        default: return qsTr("Direct message")
        }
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
            }

            DetailItem {
                label: qsTr("Username")
                value: "@" + page.details.username
                visible: page.isDirect && !!page.details.username
            }

            DetailItem {
                label: qsTr("Full name")
                value: page.details.fullName || ""
                visible: page.isDirect && !!page.details.fullName
            }

            DetailItem {
                label: qsTr("Nickname")
                value: page.details.nickname || ""
                visible: page.isDirect && !!page.details.nickname
            }

            DetailItem {
                label: qsTr("Position")
                value: page.details.position || ""
                visible: page.isDirect && !!page.details.position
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
                text: channelInfo.errorText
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
        }

        footer: Item {
            width: listView.width
            height: Theme.paddingLarge
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: channelInfo.busy || (channelMembers.busy && listView.count === 0 && !page.isDirect)
    }
}
