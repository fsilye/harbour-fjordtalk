// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Starts a direct message with one person or a group message with up to
// seven (peopleSearch, chatStarter). With nothing searched for it lists the
// team's people; tap people to choose them, then start the chat. An existing
// chat with the same people is opened instead of a new one.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string teamId
    property string words
    property string notice
    property bool asked

    function find() {
        peopleSearch.search(words, teamId)
    }

    function choose(userId) {
        notice = ""
        if (!peopleSearch.toggle(userId))
            notice = qsTr("A group message can have at most %1 other people.").arg(7)
    }

    function startText() {
        return peopleSearch.chosenCount > 1 ? qsTr("Start group message")
                                            : qsTr("Start direct message")
    }

    function start() {
        notice = ""
        asked = true
        chatStarter.start(peopleSearch.chosenIds)
    }

    function open(channelId, name, type) {
        channelsModel.refresh()
        pageStack.replace(Qt.resolvedUrl("ChatPage.qml"),
                          { channelId: channelId, channelName: name, channelType: type,
                            teamId: teamId })
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: {
        peopleSearch.clear()
        find()
    }
    Component.onDestruction: {
        if (asked && chatStarter.busy)
            chatStarter.cancel()
    }

    Timer {
        id: searchTimer

        interval: 300
        onTriggered: page.find()
    }

    Connections {
        target: chatStarter
        onStarted: if (page.asked) page.open(channelId, name, type)
        onFailed: if (page.asked) page.notice = message
    }

    SilicaListView {
        id: listView

        anchors.fill: parent
        model: peopleSearch

        header: Column {
            width: listView.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: qsTr("New message")
            }

            SearchField {
                width: parent.width
                placeholderText: qsTr("Search people")
                onTextChanged: {
                    page.words = text
                    searchTimer.restart()
                }
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: page.startText()
                enabled: peopleSearch.chosenCount > 0 && !chatStarter.busy
                onClicked: page.start()
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: page.notice
            }

            Item {
                width: 1
                height: Theme.paddingSmall
            }
        }

        delegate: MemberDelegate {
            username: model.username
            fullName: model.bot ? qsTr("Bot") + (model.fullName ? " · " + model.fullName : "")
                                : model.fullName
            avatarUrl: model.avatarUrl
            status: userStatuses.revision >= 0 ? userStatuses.track(model.userId) : ""
            chosen: model.chosen
            onClicked: page.choose(model.userId)
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !peopleSearch.busy
            text: peopleSearch.errorText.length > 0 ? qsTr("Could not find people")
                                                    : qsTr("Nobody found")
            hintText: peopleSearch.errorText
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: (peopleSearch.busy && listView.count === 0) || chatStarter.busy
    }
}
