// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    AgentReminder - the note the server shows only to the user who replied
    to an AI agent in a thread without mentioning it, with a button that
    brings the agent in after all. What it says follows Mattermost Mobile
    (app/products/agents/components/agent_mention_reminder_post, Copyright
    (c) 2015-present Mattermost, Inc., Apache-2.0); the code is FjordTalk's.

    Properties:
        agent (string)     - the agent's username.
        agentName (string) - its display name; may be empty.
        state (string)     - "", "busy", "done" or "failed", see
                             AgentAnswers::loopInState.

    Signals:
        loopIn() - the button was tapped.

    Example:
        AgentReminder {
            width: parent.width
            agent: "ai"
            state: agentAnswers.loopInState(targetId)
            onLoopIn: agentAnswers.loopIn(targetId, agent)
        }
*/
import QtQuick 2.6
import Sailfish.Silica 1.0

Column {
    id: root

    property string agent
    property string agentName
    property string state

    readonly property string shownName: "@" + (agentName.length > 0 ? agentName : agent)

    signal loopIn()

    topPadding: Theme.paddingSmall
    bottomPadding: Theme.paddingMedium
    spacing: Theme.paddingSmall

    Label {
        x: Theme.horizontalPageMargin
        width: parent.width - 2 * Theme.horizontalPageMargin
        text: root.state === "done" ? qsTr("%1 is brought in.").arg(root.shownName)
                                    : qsTr("To answer an agent, you must mention it with @.")
        wrapMode: Text.Wrap
        horizontalAlignment: Text.AlignHCenter
        font.pixelSize: Theme.fontSizeExtraSmall
        color: Theme.secondaryColor
    }

    Button {
        anchors.horizontalCenter: parent.horizontalCenter
        text: root.state === "busy" ? qsTr("Bringing in %1...").arg(root.shownName)
                                    : qsTr("Bring in %1").arg(root.shownName)
        enabled: root.state !== "busy"
        visible: root.state !== "done"
        onClicked: root.loopIn()
    }

    Label {
        x: Theme.horizontalPageMargin
        width: parent.width - 2 * Theme.horizontalPageMargin
        text: qsTr("Could not bring in %1. Try again.").arg(root.shownName)
        wrapMode: Text.Wrap
        horizontalAlignment: Text.AlignHCenter
        font.pixelSize: Theme.fontSizeExtraSmall
        color: Theme.errorColor
        visible: root.state === "failed"
    }
}
