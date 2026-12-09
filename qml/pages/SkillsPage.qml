// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Picks one of the user's skills of Mattermost Agents (skills) and runs it:
// the server fills in the chat, the agent and the user, and the text goes to
// "target" (a page with useSkill(text)), which puts it in the message being
// written; nothing is sent by itself. Pinned skills come first; the search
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
    property string notice

    function run(skillId) {
        notice = ""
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

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: page.notice.length > 0 ? page.notice : skills.errorText
            }
        }

        delegate: ListItem {
            contentHeight: Math.max(Theme.itemSizeSmall, texts.height + 2 * Theme.paddingMedium)
            onClicked: page.run(model.skillId)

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
            page.target.useSkill(text)
            pageStack.pop()
        }
        onRenderFailed: page.notice = message
    }
}
