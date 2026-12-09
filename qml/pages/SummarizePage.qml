// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// "Summarize" from ChatPage's push-up menu: the chosen AI agent sums up the
// channel (summaries). On top is the agent (tap it to choose another one,
// AgentsPage), then an instruction of the user's own, which may be empty.
// Tapping "Unread messages", "The last 7 days" or "The last 14 days" asks at
// once; "Choose dates" sums up the days between two dates, at most 14. The
// agent writes the summary in the direct chat with the user, and AgentPage
// takes this page's place to show it; the user can go on talking about it
// there. Needs Mattermost Professional or higher on the server.
// Follows Mattermost Mobile (app/products/agents/components/
// channel_summary_sheet, Copyright (c) 2015-present Mattermost, Inc.,
// Apache-2.0).
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string channelId
    property string channelName
    property string teamId
    property real unreadSince // ms; 0 when not known
    property string notice
    property date firstDay: new Date(new Date().getTime() - 6 * 24 * 3600 * 1000)
    property date lastDay: new Date()
    readonly property int days: summaries.daysIn(firstDay, lastDay)
    readonly property bool daysFit: days >= 1 && days <= 14

    function summarize(days) {
        notice = ""
        if (days > 0)
            summaries.summarizeDays(channelId, teamId, days, instruction.text)
        else
            summaries.summarizeUnread(channelId, teamId, unreadSince, instruction.text)
    }

    function summarizeRange() {
        notice = ""
        summaries.summarizeRange(channelId, teamId, firstDay, lastDay, instruction.text)
    }

    // first: the first day, else the last one.
    function askForDay(first) {
        var picker = pageStack.push("Sailfish.Silica.DatePickerDialog",
                                    { date: first ? firstDay : lastDay })
        picker.accepted.connect(function() {
            var day = new Date(picker.year, picker.month - 1, picker.day)
            if (first)
                firstDay = day
            else
                lastDay = day
        })
    }

    function open(agentId, chatId, postId) {
        agentChat.showConversation(agentId, chatId, postId)
        pageStack.replace(Qt.resolvedUrl("AgentPage.qml"))
    }

    allowedOrientations: Orientation.All

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge
        enabled: !summaries.busy

        Column {
            id: column

            width: parent.width

            PageHeader {
                title: qsTr("Summarize")
                description: page.channelName
            }

            AgentDelegate {
                name: agentsModel.chosenName
                detail: agentsModel.chosenLlm
                avatarUrl: ""
                onClicked: pageStack.push(Qt.resolvedUrl("AgentsPage.qml"))
            }

            TextArea {
                id: instruction

                width: parent.width
                label: qsTr("Your own instruction, if any")
                placeholderText: qsTr("For example: only what concerns me")
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: page.notice
            }

            Repeater {
                model: [{ days: 0, text: qsTr("Unread messages") },
                        { days: 7, text: qsTr("The last 7 days") },
                        { days: 14, text: qsTr("The last 14 days") }]

                BackgroundItem {
                    width: column.width
                    onClicked: page.summarize(modelData.days)

                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2 * Theme.horizontalPageMargin
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.text
                        color: highlighted ? Theme.highlightColor : Theme.primaryColor
                    }
                }
            }

            SectionHeader {
                text: qsTr("Choose dates")
            }

            ValueButton {
                label: qsTr("From")
                value: Qt.formatDate(page.firstDay, Qt.DefaultLocaleShortDate)
                onClicked: page.askForDay(true)
            }

            ValueButton {
                label: qsTr("To")
                value: Qt.formatDate(page.lastDay, Qt.DefaultLocaleShortDate)
                onClicked: page.askForDay(false)
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: page.daysFit ? qsTr("%n day(s)", "", page.days)
                                   : qsTr("Choose at most 14 days, the first one first.")
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: page.daysFit ? Theme.secondaryHighlightColor : Theme.errorColor
            }

            Item {
                width: parent.width
                height: Theme.paddingLarge
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Summarize these days")
                enabled: page.daysFit
                onClicked: page.summarizeRange()
            }
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: summaries.busy
    }

    Connections {
        target: summaries
        onStarted: if (page.status === PageStatus.Active) page.open(agentId, channelId, postId)
        onFailed: if (page.status === PageStatus.Active) page.notice = message
    }
}
