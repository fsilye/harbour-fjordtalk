// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// "Rewrite with AI" from ChatPage's push-up menu: the chosen AI agent
// rewrites the message being written (rewriter). On top is the agent (tap it
// to choose another one, AgentsPage). Tapping a choice (shorter, longer,
// better written, spelling and grammar, simpler, summed up, or translated
// into English or the phone's language) or writing an instruction of one's
// own asks for a new text. It is shown next to the old one first: "Use it"
// puts it in the message on "target" (useRewrite(text); ChatPage can undo
// it), "Try again" asks anew, "Other choices" goes back. Without a message
// ("Write with AI") the agent writes one from the instruction.
// Follows Mattermost Mobile (app/products/agents/screens/rewrite_options,
// Copyright (c) 2015-present Mattermost, Inc., Apache-2.0).
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property var target
    property string message
    readonly property bool writing: message.trim().length === 0
    property string suggestion
    property string notice
    property bool asked // the rewriter's answer is for this page
    property var lastAsk: ({ action: "", instruction: "" })
    readonly property string language: Qt.locale().nativeLanguageName
    readonly property bool englishPhone: Qt.locale().name.indexOf("en") === 0

    function ask(action, instruction) {
        notice = ""
        asked = true
        lastAsk = { action: action, instruction: instruction || "" }
        rewriter.rewrite(message, action, lastAsk.instruction)
    }

    function translateInto(name) {
        ask("custom", "Translate the message into " + name
                      + ". Keep its meaning, tone and formatting.")
    }

    function use() {
        target.useRewrite(suggestion)
        pageStack.pop()
    }

    function choices() {
        var list = [{ action: "shorten", text: qsTr("Shorter") },
                    { action: "elaborate", text: qsTr("Longer") },
                    { action: "improve_writing", text: qsTr("Better written") },
                    { action: "fix_spelling", text: qsTr("Fix spelling and grammar") },
                    { action: "simplify", text: qsTr("Simpler") },
                    { action: "summarize", text: qsTr("Summed up") },
                    { action: "english", text: qsTr("Translate into English") }]
        if (!englishPhone && language.length > 0)
            list.push({ action: "phone", text: qsTr("Translate into %1").arg(language) })
        return list
    }

    function choose(action) {
        if (action === "english")
            translateInto("English")
        else if (action === "phone")
            translateInto(language)
        else
            ask(action)
    }

    allowedOrientations: Orientation.All
    Component.onDestruction: {
        if (asked)
            rewriter.cancel()
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge
        enabled: !rewriter.busy

        Column {
            id: column

            width: parent.width

            PageHeader {
                title: page.writing ? qsTr("Write with AI") : qsTr("Rewrite with AI")
            }

            AgentDelegate {
                name: agentsModel.chosenName
                detail: agentsModel.chosenLlm
                avatarUrl: ""
                onClicked: pageStack.push(Qt.resolvedUrl("AgentsPage.qml"))
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: page.notice
            }

            Column {
                width: parent.width
                spacing: Theme.paddingMedium
                visible: page.suggestion.length > 0

                SectionHeader {
                    text: qsTr("Suggestion")
                }

                ParagraphLabel {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    text: page.suggestion
                    textFormat: Text.PlainText
                    color: Theme.highlightColor
                }

                SectionHeader {
                    text: qsTr("Your message")
                    visible: !page.writing
                }

                ParagraphLabel {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    text: page.message
                    textFormat: Text.PlainText
                    color: Theme.secondaryColor
                    visible: !page.writing
                }

                Item {
                    width: parent.width
                    height: Theme.paddingLarge
                }

                Button {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: qsTr("Use it")
                    onClicked: page.use()
                }

                Button {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: qsTr("Try again")
                    onClicked: page.ask(page.lastAsk.action, page.lastAsk.instruction)
                }

                Button {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: qsTr("Other choices")
                    onClicked: page.suggestion = ""
                }
            }

            Column {
                width: parent.width
                visible: page.suggestion.length === 0

                Repeater {
                    model: page.writing ? [] : page.choices()

                    BackgroundItem {
                        width: column.width
                        onClicked: page.choose(modelData.action)

                        Label {
                            x: Theme.horizontalPageMargin
                            width: parent.width - 2 * Theme.horizontalPageMargin
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData.text
                            color: highlighted ? Theme.highlightColor : Theme.primaryColor
                        }
                    }
                }

                TextArea {
                    id: instruction

                    width: parent.width
                    label: page.writing ? qsTr("What should the agent write?")
                                        : qsTr("Your own instruction")
                    placeholderText: label
                }

                Button {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: page.writing ? qsTr("Write it") : qsTr("Rewrite it so")
                    enabled: instruction.text.trim().length > 0
                    onClicked: page.ask("custom", instruction.text)
                }
            }
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: rewriter.busy
    }

    Connections {
        target: rewriter
        onRewritten: {
            if (page.asked)
                page.suggestion = text
            page.asked = false
        }
        onFailed: {
            if (page.asked)
                page.notice = message
            page.asked = false
        }
    }
}
