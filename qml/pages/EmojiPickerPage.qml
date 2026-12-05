// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The emoji picker (emojiModel): a search field, a bar with the categories
// - frequently used first - and a grid of Mattermost's emoji pictures from
// the server. Picking one emits picked(text, name) - the characters to
// insert and the short name reactions use - and goes back to the chat.
//
// The search field and the category bar stay put above the grid (they are
// not its header): the grid is rebuilt as the user types, and a field
// inside it would lose focus - and the keyboard - on every letter.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    readonly property int columns: Math.max(6, Math.floor(width / Theme.itemSizeSmall))

    signal picked(string text, string name)

    function choose(row) {
        var name = emojiModel.nameAt(row)
        var text = emojiModel.pick(row)
        if (text.length > 0)
            picked(text, name)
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

    // The search runs a moment after the last letter, not on every one.
    Timer {
        id: searchDelay

        interval: 250
        onTriggered: emojiModel.filter = searchField.text
    }

    Column {
        id: searchArea

        width: parent.width

        PageHeader {
            title: qsTr("Emoji")
        }

        SearchField {
            id: searchField

            width: parent.width
            placeholderText: qsTr("Search emoji")
            inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
            EnterKey.iconSource: "image://theme/icon-m-enter-close"
            EnterKey.onClicked: focus = false
            onTextChanged: searchDelay.restart()
        }

        // The categories, each shown by one of its emojis.
        SilicaListView {
            width: parent.width
            height: visible ? Theme.itemSizeSmall : 0
            orientation: ListView.Horizontal
            model: emojiModel.categories
            visible: searchField.text.length === 0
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
            text: searchField.text.length > 0 ? qsTr("Search results")
                                              : page.categoryTitle(page.currentKey())
        }
    }

    SilicaGridView {
        id: grid

        anchors {
            top: searchArea.bottom
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        clip: true
        model: emojiModel
        cellWidth: width / page.columns
        cellHeight: cellWidth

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
