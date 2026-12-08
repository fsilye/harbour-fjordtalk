// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// To the right of AgentPage: the server's AI agents that the user may use,
// each with its language model (agentsModel). Tapping one makes it the chosen
// one and leads back to the chat, which is then with that agent.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    function choose(agentId) {
        agentsModel.choose(agentId)
        pageStack.navigateBack()
    }

    allowedOrientations: Orientation.All

    SilicaListView {
        id: listView

        anchors.fill: parent
        model: agentsModel

        header: PageHeader {
            title: qsTr("Choose agent and model")
            description: session.accountSiteName
        }

        delegate: AgentDelegate {
            name: model.name
            detail: model.llm
            avatarUrl: model.avatarUrl
            chosen: model.chosen
            onClicked: page.choose(model.agentId)
        }

        footer: Item {
            width: listView.width
            height: explanation.height + 2 * Theme.paddingLarge

            ParagraphLabel {
                id: explanation

                y: Theme.paddingLarge
                text: qsTr("Your administrator decides which language model each agent uses. Each agent has a conversation of its own.")
            }
        }

        VerticalScrollDecorator {}
    }
}
