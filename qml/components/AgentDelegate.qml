// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    AgentDelegate - a list row for an AI agent: its picture (a robot when it
    has none), its name and, below it, its language model. The chosen one is
    highlighted and has a check mark. Grows with the system text size.

    Properties:
        name (string)       - the agent's name.
        detail (string)     - second line; hidden when empty.
        avatarUrl (url)     - the picture; empty for none.
        chosen (bool)       - this is the one in use.

    Example:
        delegate: AgentDelegate {
            name: model.name
            detail: model.llm
            avatarUrl: model.avatarUrl
            chosen: model.chosen
            onClicked: backend.choose(model.agentId)
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0
import "." // the FontScale singleton needs an explicit import

ListItem {
    id: root

    property string name
    property string detail
    property string avatarUrl
    property bool chosen

    readonly property bool lit: highlighted || chosen

    contentHeight: Math.max(Theme.itemSizeSmall, picture.height * 0.8 + 2 * Theme.paddingMedium,
                            texts.height + 2 * Theme.paddingMedium)

    // As large as the icons of ChannelDelegate.
    LineIcon {
        id: picture

        anchors {
            left: parent.left
            leftMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
        name: "agent"
        size: Theme.iconSizeMedium * FontScale.factor
        highlighted: root.lit
        visible: !avatar.ready
    }

    Avatar {
        id: avatar

        anchors.centerIn: picture
        source: root.avatarUrl
        size: picture.size * 0.8
    }

    Column {
        id: texts

        anchors {
            left: picture.right
            leftMargin: Theme.paddingLarge
            right: check.left
            rightMargin: Theme.paddingMedium
            verticalCenter: parent.verticalCenter
        }

        Label {
            width: parent.width
            text: root.name
            textFormat: Text.PlainText
            truncationMode: TruncationMode.Fade
            color: root.lit ? Theme.highlightColor : Theme.primaryColor
        }

        Label {
            width: parent.width
            text: root.detail
            textFormat: Text.PlainText
            truncationMode: TruncationMode.Fade
            font.pixelSize: Theme.fontSizeExtraSmall
            color: root.lit ? Theme.secondaryHighlightColor : Theme.secondaryColor
            visible: text.length > 0
        }
    }

    HighlightImage {
        id: check

        anchors {
            right: parent.right
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
        width: root.chosen ? Theme.iconSizeMedium : 0
        source: "image://theme/icon-m-acknowledge"
        highlighted: true
        visible: root.chosen
    }
}
