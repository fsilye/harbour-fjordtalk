// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Searching the messages of a team (messageSearch), from the pulley menu of
// ChannelsPage. The server reads the terms: all the words must be in a
// message, "exact words", -word leaves out, from:username, in:channel,
// on:, after: and before: a day. Before the first search the tips below the
// search bar add these; the days are picked in a DatePickerDialog. While
// writing from: or in: people or channels are suggested (suggestions,
// without a chat). Enter or the search button searches; more results come
// at the end of the list. Tapping a result opens its chat with the message
// in view.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string teamId
    property string teamName
    property bool started

    // label: shown; term: added to the search bar.
    readonly property var tips: [
        { label: "from:", term: "from:", about: qsTr("Messages from a person") },
        { label: "in:", term: "in:", about: qsTr("Messages in a channel") },
        { label: "on:", term: "on:", about: qsTr("Messages from a day") },
        { label: "after:", term: "after:", about: qsTr("Messages after a day") },
        { label: "before:", term: "before:", about: qsTr("Messages before a day") },
        { label: "-", term: "-", about: qsTr("Leave out messages with a word, as in -lunch") },
        { label: "\"…\"", term: "\"", about: qsTr("Messages with the exact words in quotes") }
    ]

    function search() {
        suggestions.search("", "")
        messageSearch.search(teamId, searchBar.text)
    }

    // The word being written: the last one.
    function lastWord() {
        var text = searchBar.text
        return text.substring(text.lastIndexOf(" ") + 1)
    }

    // People for from:, channels for in:.
    function suggest() {
        var word = lastWord()
        suggestions.setChat("", "", teamId)
        if (word.indexOf("from:") === 0)
            suggestions.search("@", word.substring(5).replace(/^@/, ""))
        else if (word.indexOf("in:") === 0)
            suggestions.search("~", word.substring(3).replace(/^~/, ""))
        else
            suggestions.search("", "")
    }

    // written: from suggestions.pick(), as "@kari" or "~town-square".
    function complete(written) {
        var word = lastWord()
        var text = searchBar.text
        searchBar.text = text.substring(0, text.length - word.length)
                + word.substring(0, word.indexOf(":") + 1) + written.substring(1) + " "
    }

    function addTerm(term) {
        var text = searchBar.text
        var space = text.length > 0 && text.slice(-1) !== " " ? " " : ""
        searchBar.text = text + space + term
        searchBar.openKeyboard()
    }

    function useTip(term) {
        if (term === "on:" || term === "after:" || term === "before:")
            askForDay(term)
        else
            addTerm(term)
    }

    function askForDay(term) {
        var picker = pageStack.push("Sailfish.Silica.DatePickerDialog", { date: new Date() })
        picker.accepted.connect(function() {
            var day = new Date(picker.year, picker.month - 1, picker.day)
            page.addTerm(term + Qt.formatDate(day, "yyyy-MM-dd") + " ")
        })
    }

    function openMessage(message) {
        channelsModel.markViewed(message.channelId)
        pageStack.push(Qt.resolvedUrl("ChatPage.qml"),
                       { channelId: message.channelId, channelName: message.channelName,
                         channelType: message.channelType, focusPostId: message.postId,
                         focusAt: message.postAt })
    }

    allowedOrientations: Orientation.All
    onStatusChanged: {
        if (status === PageStatus.Active && !started) {
            started = true
            searchBar.openKeyboard()
        }
    }
    Component.onDestruction: messageSearch.clear()

    Column {
        id: head

        width: parent.width

        PageHeader {
            title: qsTr("Search messages")
            description: page.teamName
        }

        SearchBar {
            id: searchBar

            width: parent.width
            placeholderText: qsTr("Search messages")
            onTextChanged: page.suggest()
            onAccepted: page.search()
        }
    }

    SilicaListView {
        id: listView

        anchors {
            top: head.bottom
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        clip: true
        model: messageSearch
        onAtYEndChanged: {
            if (atYEnd && count > 0)
                messageSearch.loadMore()
        }

        header: Column {
            width: listView.width
            visible: messageSearch.terms.length === 0
            height: visible ? implicitHeight : 0

            SectionHeader {
                text: qsTr("Search with")
            }

            Repeater {
                model: page.tips

                BackgroundItem {
                    width: parent.width
                    height: Math.max(Theme.itemSizeSmall, about.height + 2 * Theme.paddingSmall)
                    onClicked: page.useTip(modelData.term)

                    Label {
                        id: label

                        x: Theme.horizontalPageMargin
                        width: Theme.itemSizeLarge
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.label
                        font.bold: true
                        color: parent.highlighted ? Theme.highlightColor : Theme.primaryColor
                    }

                    Label {
                        id: about

                        anchors {
                            left: label.right
                            right: parent.right
                            rightMargin: Theme.horizontalPageMargin
                            verticalCenter: parent.verticalCenter
                        }
                        text: modelData.about
                        wrapMode: Text.Wrap
                        font.pixelSize: Theme.fontSizeSmall
                        color: parent.highlighted ? Theme.secondaryHighlightColor
                                                  : Theme.secondaryColor
                    }
                }
            }
        }

        delegate: SavedMessageDelegate {
            author: model.author
            channelName: model.channelName
            html: model.html
            fileNames: model.fileNames
            createdAt: model.createdAt
            onClicked: page.openMessage({ postId: model.postId, postAt: model.postAt,
                                          channelId: model.channelId,
                                          channelName: model.channelName,
                                          channelType: model.channelType })
        }

        footer: Item {
            width: listView.width
            height: messageSearch.busy && listView.count > 0 ? Theme.itemSizeLarge : 0

            BusyIndicator {
                anchors.centerIn: parent
                running: parent.height > 0
            }
        }

        ViewPlaceholder {
            enabled: messageSearch.terms.length > 0 && listView.count === 0
                     && !messageSearch.busy
            text: messageSearch.errorText.length > 0 ? qsTr("Could not search")
                                                     : qsTr("No messages found")
            hintText: messageSearch.errorText.length > 0 ? messageSearch.errorText
                                                         : qsTr("Try other words, or fewer.")
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: messageSearch.busy && listView.count === 0
    }

    // Over the results, right below the search bar.
    SuggestionList {
        anchors.top: head.bottom
        width: parent.width
        maximumHeight: page.height - head.height
        model: page.status === PageStatus.Active ? suggestions : null
        onChosen: page.complete(suggestions.pick(index))
    }
}
