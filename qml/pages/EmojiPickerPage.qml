// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The emoji picker (emojiModel): a search field, a bar with the categories
// - frequently used first - and a grid of Mattermost's emoji pictures from
// the server. Picking one emits picked(text) and goes back to the chat.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    readonly property int columns: Math.max(6, Math.floor(width / Theme.itemSizeSmall))

    signal picked(string text)

    function choose(row) {
        var text = emojiModel.pick(row)
        if (text.length > 0)
            picked(text)
        pageStack.pop()
    }

    function categoryTitle(key) {
        var titles = {
            "frequent": qsTr("Frequently used"), "smileys-emotion": qsTr("Smileys & emotion"),
            "people-body": qsTr("People & body"), "animals-nature": qsTr("Animals & nature"),
            "food-drink": qsTr("Food & drink"), "activities": qsTr("Activities"),
            "travel-places": qsTr("Travel & places"), "objects": qsTr("Objects"),
            "symbols": qsTr("Symbols"), "flags": qsTr("Flags"), "custom": qsTr("Mattermost")
        }
        return titles[key] || key
    }

    function currentKey() {
        var categories = emojiModel.categories
        for (var i = 0; i < categories.length; ++i) {
            if (categories[i].index === emojiModel.category)
                return categories[i].key
        }
        return ""
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: {
        emojiModel.filter = ""
        emojiModel.category = emojiModel.startCategory()
    }

    SilicaGridView {
        id: grid

        anchors.fill: parent
        model: emojiModel
        cellWidth: width / page.columns
        cellHeight: cellWidth

        header: Column {
            width: grid.width

            PageHeader {
                title: qsTr("Emoji")
            }

            SearchField {
                width: parent.width
                placeholderText: qsTr("Search emoji")
                inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                onTextChanged: emojiModel.filter = text
            }

            // The categories, each shown by one of its emojis.
            SilicaListView {
                width: parent.width
                height: Theme.itemSizeSmall
                orientation: ListView.Horizontal
                model: emojiModel.categories
                visible: emojiModel.filter.length === 0
                clip: true

                delegate: BackgroundItem {
                    width: Theme.itemSizeSmall
                    height: width
                    highlighted: down || emojiModel.category === modelData.index
                    onClicked: emojiModel.category = modelData.index

                    Image {
                        anchors.centerIn: parent
                        width: Theme.iconSizeMedium
                        height: width
                        sourceSize.width: width
                        sourceSize.height: height
                        source: modelData.imageUrl
                        asynchronous: true
                    }
                }
            }

            SectionHeader {
                text: emojiModel.filter.length > 0 ? qsTr("Search results")
                                                   : page.categoryTitle(page.currentKey())
            }
        }

        delegate: BackgroundItem {
            width: grid.cellWidth
            height: grid.cellHeight
            onClicked: page.choose(index)

            Image {
                anchors.centerIn: parent
                width: Math.round(grid.cellWidth * 0.7)
                height: width
                sourceSize.width: width
                sourceSize.height: height
                source: model.imageUrl
                asynchronous: true
            }
        }

        ViewPlaceholder {
            enabled: grid.count === 0
            text: emojiModel.filter.length > 0 ? qsTr("No emoji found")
                                               : qsTr("No frequently used emoji yet")
            hintText: emojiModel.filter.length > 0 ? ""
                                                   : qsTr("The emoji you pick most appear here.")
        }

        VerticalScrollDecorator {}
    }
}
