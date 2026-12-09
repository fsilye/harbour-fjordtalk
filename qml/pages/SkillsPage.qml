// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Picks one of the user's skills of Mattermost Agents (skills) and runs it:
// the server fills in the chat, the agent and the user, and the text goes to
// "target", a page with useSkill(text) and runSkill(text). With "sends" (the
// chat with an agent) a tap runs the skill at once (runSkill: it is sent, as
// Mattermost's agent chat does) and holding it offers "Edit before sending"
// (useSkill: it goes into the message being written). In other chats a tap
// always puts it into the message, as the others see what is sent. Pinned skills come first; the search
// field filters by name and description. On top is the agent it is for
// (agentsModel.chosen…; tap it to choose another one), unless the page was
// opened from the chat with an agent. Skills are made in Mattermost's web or
// desktop app.
// Follows Mattermost Agents' webapp (mattermost-plugin-agents, webapp/src/
// components/custom_prompts/custom_prompts_dropdown.tsx, Apache-2.0).
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property var target
    property string channelId
    property bool showAgent: true
    property bool sends // a tap sends the skill
    property bool editing // the skill being rendered goes into the message
    property string notice

    function run(skillId, edit) {
        notice = ""
        editing = edit || !sends
        skills.render(skillId, channelId, agentsModel.chosenId)
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: {
        skills.filter = ""
        skills.load()
    }
    Component.onDestruction: skills.cancelRender()

    SilicaListView {
        id: listView

        anchors.fill: parent
        model: skills
        enabled: !skills.rendering

        header: Column {
            width: listView.width

            PageHeader {
                title: qsTr("Skills")
            }

            AgentDelegate {
                name: agentsModel.chosenName
                detail: agentsModel.chosenLlm
                avatarUrl: ""
                visible: page.showAgent
                onClicked: pageStack.push(Qt.resolvedUrl("AgentsPage.qml"))
            }

            SearchBar {
                width: parent.width
                placeholderText: qsTr("Search skills")
                onTextChanged: skills.filter = text
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: page.sends ? qsTr("Tap a skill to run it. Hold it to edit the text before sending.")
                                 : qsTr("Tap a skill to put it in your message.")
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryHighlightColor
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: page.notice.length > 0 ? page.notice : skills.errorText
            }
        }

        delegate: ListItem {
            contentHeight: Math.max(Theme.itemSizeSmall, texts.height + 2 * Theme.paddingMedium)
            menu: page.sends ? editMenu : null
            onClicked: page.run(model.skillId, false)

            Component {
                id: editMenu

                ContextMenu {
                    MenuItem {
                        text: qsTr("Edit before sending")
                        onClicked: page.run(model.skillId, true)
                    }
                }
            }

            Column {
                id: texts

                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter

                Label {
                    width: parent.width
                    text: model.pinned ? "★ " + model.name : model.name
                    textFormat: Text.PlainText
                    truncationMode: TruncationMode.Fade
                    color: highlighted ? Theme.highlightColor : Theme.primaryColor
                }

                Label {
                    width: parent.width
                    text: model.description
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
                    visible: text.length > 0
                }
            }
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !skills.busy
            text: skills.filter.length > 0 ? qsTr("No skills found") : qsTr("No skills yet")
            hintText: skills.filter.length > 0 ? ""
                      : qsTr("Make skills in Mattermost's web or desktop app: AI Actions, then Skills.")
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: skills.rendering || (skills.busy && listView.count === 0)
    }

    Connections {
        target: skills
        onRendered: {
            if (page.editing)
                page.target.useSkill(text)
            else
                page.target.runSkill(text)
            pageStack.pop()
        }
        onRenderFailed: page.notice = message
    }
}
