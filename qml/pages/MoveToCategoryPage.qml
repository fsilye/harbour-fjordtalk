// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Picks the category of the chat list a chat is moved to (chatCategories).
// The one it is in now is highlighted. New categories are made in
// Mattermost's web or desktop app.
import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    id: page

    property string channelId
    property string channelName
    property bool direct

    function moveTo(categoryId) {
        chatCategories.move(channelId, categoryId)
        pageStack.pop()
    }

    allowedOrientations: Orientation.All

    SilicaListView {
        id: listView

        anchors.fill: parent
        model: chatCategories.choices(page.channelId, page.direct)

        header: PageHeader {
            title: qsTr("Move to category")
            description: page.channelName
        }

        delegate: BackgroundItem {
            width: listView.width
            highlighted: down || modelData.current
            onClicked: page.moveTo(modelData.id)

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter
                text: modelData.name
                textFormat: Text.PlainText
                truncationMode: TruncationMode.Fade
                color: parent.highlighted ? Theme.highlightColor : Theme.primaryColor
            }
        }

        VerticalScrollDecorator {}
    }
}
