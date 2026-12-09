// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The conversation with one of the server's AI agents (agentChat). The header
// shows the chosen agent and its language model; swipe left or tap it to
// choose another one (AgentsPage). The answer appears as it is written
// (agentAnswers), with "Stop" below it, and "Regenerate" when it is finished.
// Push up on the input area for a new conversation and for skills
// (SkillsPage); the pinned skills are buttons while the conversation is empty.
// Running a skill sends it at once; it can be edited first from SkillsPage. Tapping a message copies
// its text.
// Follows Mattermost Mobile (app/products/agents/screens/agent_chat and
// components/controls_bar, Copyright (c) 2015-present Mattermost, Inc.,
// Apache-2.0).
import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    readonly property string answerId: agentChat.answerId
    readonly property bool answering: agentAnswers.revision >= 0 && agentAnswers.isBusy(answerId)
    readonly property bool waiting: agentAnswers.revision >= 0 && agentAnswers.isWaiting(answerId)
    readonly property bool appActive: Qt.application.active
    readonly property bool inUse: appActive && status === PageStatus.Active
    // For harbour-fjordtalk.qml: its messages need no notification.
    readonly property string shownChannelId: inUse ? agentChat.channelId : ""
    // The end of the conversation is in view; what is written scrolls in.
    property bool following: true
    property bool unseen // the server does not know the answer as read yet
    property string notice
    property int chatTicket
    property int watchTicket
    property bool renderingHere // a pinned skill was tapped
    property bool sendingInput // what is sent is the written message

    function watch() {
        typingWatcher.leave(watchTicket)
        watchTicket = typingWatcher.watch(agentChat.channelId)
    }

    function markSeen() {
        if (!unseen || !inUse || agentChat.channelId.length === 0)
            return
        unseen = false
        channelsModel.markViewed(agentChat.channelId)
    }

    function showLatest() {
        listView.positionViewAtBeginning()
        following = true
    }

    // A skill is sent at once; what is written stays.
    function runSkill(text) {
        notice = ""
        sendingInput = false
        agentChat.send(text)
    }

    // From SkillsPage, "Edit before sending": the text goes into the message.
    function useSkill(text) {
        var written = chatInput.content()
        chatInput.setText(written.trim().length > 0 ? written + "\n\n" + text : text)
    }

    function openSkills() {
        pageStack.push(Qt.resolvedUrl("SkillsPage.qml"),
                       { target: page, channelId: agentChat.channelId, showAgent: false,
                         sends: true })
    }

    function copy(text) {
        if (text.length === 0)
            return
        Clipboard.text = text
        Notices.show(qsTr("Text copied"), Notice.Short)
    }

    // The newest message grows upwards: what the user reads in it stays.
    function keepPlace(growth) {
        if (!following)
            listView.contentY -= growth
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: {
        chatInput.setText(agentChat.draft)
        chatTicket = agentChat.open()
        // An earlier page may have opened the same chat.
        if (watchTicket === 0 && agentChat.channelId.length > 0)
            watch()
        agentsModel.load()
        skills.load()
    }
    Component.onDestruction: {
        typingWatcher.leave(watchTicket)
        agentChat.close(chatTicket)
    }
    onInUseChanged: markSeen()
    onAppActiveChanged: {
        if (!appActive)
            return
        typingWatcher.wake()
        agentPosts.catchUp()
    }
    onStatusChanged: {
        if (status === PageStatus.Active && !canNavigateForward)
            pageStack.pushAttached(Qt.resolvedUrl("AgentsPage.qml"))
        else if (status === PageStatus.Deactivating)
            agentChat.draft = chatInput.content()
    }

    PageHeader {
        id: header

        title: agentsModel.chosenName
        description: agentsModel.chosenLlm
    }

    MouseArea {
        anchors.fill: header
        onClicked: pageStack.navigateForward()
    }

    SilicaListView {
        id: listView

        anchors {
            top: header.bottom
            left: parent.left
            right: parent.right
            bottom: inputArea.top
        }
        clip: true
        model: agentPosts
        // Row 0 is the newest message; it sits at the bottom.
        verticalLayoutDirection: ListView.BottomToTop
        onMovementEnded: page.following = atYEnd

        delegate: PostDelegate {
            property real lastHeight

            author: model.own ? model.author : agentsModel.chosenName
            avatarUrl: model.avatarUrl
            html: model.agent && agentAnswers.revision >= 0
                  ? agentAnswers.show(model.postId, model.html) : model.html
            createdAt: model.createdAt
            own: model.own
            system: model.system
            dayStart: model.dayStart
            groupStart: model.groupStart
            groupEnd: model.groupEnd
            onHeightChanged: {
                if (model.index === 0 && lastHeight > 0)
                    page.keepPlace(height - lastHeight)
                lastHeight = height
            }
            onClicked: page.copy(model.message)
        }

        ViewPlaceholder {
            readonly property string problem: agentChat.errorText.length > 0 ? agentChat.errorText
                                                                              : agentPosts.errorText

            enabled: listView.count === 0 && !agentPosts.busy
            text: problem.length > 0 ? qsTr("Could not load messages")
                                     : qsTr("Ask %1").arg(agentsModel.chosenName)
            hintText: problem.length > 0 ? problem
                      : qsTr("What you write is sent to the AI service that your administrator has chosen. Check important answers: they can be wrong.")
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: listView
        size: BusyIndicatorSize.Large
        running: agentPosts.busy && listView.count === 0
    }

    // Pushing it up opens the menu at the very bottom of the screen.
    SilicaFlickable {
        id: inputArea

        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        height: inputColumn.height
        contentHeight: height

        Rectangle {
            anchors.fill: parent
            color: Theme.rgba(Theme.highlightDimmerColor, 0.6)

            Rectangle {
                width: parent.width
                height: 1
                color: Theme.rgba(Theme.primaryColor, 0.2)
            }
        }

        Column {
            id: inputColumn

            width: parent.width
            topPadding: Theme.paddingMedium
            bottomPadding: Theme.paddingSmall
            spacing: Theme.paddingSmall

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: page.notice.length > 0 ? page.notice
                                             : listView.count > 0 ? agentPosts.errorText : ""
            }

            // The pinned skills, at most four, to begin a conversation with.
            Flow {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                spacing: Theme.paddingMedium
                visible: listView.count === 0 && skills.pinned.length > 0
                         && agentChat.channelId.length > 0

                Repeater {
                    model: skills.pinned.slice(0, 4)

                    Button {
                        preferredWidth: Theme.buttonWidthExtraSmall
                        text: modelData.name
                        enabled: !skills.rendering
                        onClicked: {
                            page.notice = ""
                            page.renderingHere = true
                            skills.render(modelData.skillId, agentChat.channelId, agentsModel.chosenId)
                        }
                    }
                }
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                preferredWidth: Theme.buttonWidthSmall
                text: page.answering ? qsTr("Stop") : qsTr("Regenerate")
                visible: page.answering || (agentChat.regenerable && !page.waiting)
                onClicked: {
                    page.notice = ""
                    if (page.answering)
                        agentAnswers.stop(page.answerId)
                    else
                        agentAnswers.regenerate(page.answerId)
                }
            }

            ChatInput {
                id: chatInput

                width: parent.width
                placeholderText: qsTr("Write to the agent")
                busy: agentPosts.sending || agentChat.channelId.length === 0
                onSendRequested: {
                    page.notice = ""
                    page.sendingInput = true
                    agentChat.send(text)
                }
            }
        }

        PushUpMenu {
            MenuItem {
                text: qsTr("New conversation")
                enabled: listView.count > 0
                onClicked: agentChat.startAfresh()
            }

            MenuItem {
                text: qsTr("Skills")
                visible: skills.available
                enabled: agentChat.channelId.length > 0
                onClicked: page.openSkills()
            }

            MenuItem {
                text: qsTr("Choose agent and model")
                onClicked: pageStack.navigateForward()
            }
        }
    }

    Connections {
        target: agentChat
        onChannelIdChanged: page.watch()
    }

    Connections {
        target: agentAnswers
        onFailed: page.notice = message
    }

    Connections {
        target: skills
        onRendered: {
            if (page.renderingHere)
                page.runSkill(text)
            page.renderingHere = false
        }
        onRenderFailed: {
            if (page.renderingHere)
                page.notice = message
            page.renderingHere = false
        }
    }

    Connections {
        target: agentsModel
        onFailed: page.notice = message
    }

    Connections {
        target: agentPosts
        onArrived: {
            page.unseen = true
            page.markSeen()
        }
        onSent: {
            if (page.sendingInput)
                chatInput.clear()
            page.sendingInput = false
            page.showLatest()
        }
        onCountChanged: {
            if (page.following && !listView.moving)
                page.showLatest()
        }
    }
}
