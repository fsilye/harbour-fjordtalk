// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Who reacted on a message (ReactionsModel, "reactionsModel"), from a
// reaction held in a chat or "See who reacted" in the message menu, as
// Mattermost Mobile's reactions list: a row of emojis to choose from ("All"
// first, each with its count) and the people below. Tapping a person opens
// their profile. Loads when it becomes active (reactionsModel is shared)
// and when the message's reactions change.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string postId
    property var posts // the PostsModel the message is in
    property string teamId
    // The emoji to show first; "" = all.
    property string emojiName

    // The reactions shown, to see whether they changed.
    property string shownReactions

    // The chosen emoji stays chosen while someone still reacts with it.
    function load() {
        var reactions = posts.reactionUsers(postId)
        shownReactions = JSON.stringify(reactions)
        reactionsModel.load(reactions)
        var used = reactions.some(function(r) { return r.emojiName === emojiName })
        reactionsModel.filter = used ? emojiName : ""
    }

    // Someone reacted or took a reaction back.
    function reloadIfChanged() {
        if (JSON.stringify(posts.reactionUsers(postId)) === shownReactions)
            return
        emojiName = reactionsModel.filter
        load()
    }

    function showPerson(userId) {
        pageStack.push(Qt.resolvedUrl("UserProfilePage.qml"), { userId: userId, teamId: teamId })
    }

    objectName: "reactionsPage"
    allowedOrientations: Orientation.All
    // reactionsModel is shared: another message's reactions may have been
    // shown meanwhile (a chat opened from a profile).
    onStatusChanged: {
        if (status === PageStatus.Activating)
            load()
    }

    Connections {
        target: page.posts
        onDataChanged: page.reloadIfChanged()
    }

    SilicaListView {
        id: listView

        anchors.fill: parent
        model: reactionsModel

        header: Column {
            width: listView.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: qsTr("Reactions")
                description: qsTr("%n reaction(s)", "", reactionsModel.total)
            }

            // "All", then each emoji with its count.
            Flow {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                spacing: Theme.paddingMedium

                ReactionBadge {
                    text: qsTr("All %1").arg(reactionsModel.total)
                    own: reactionsModel.filter.length === 0
                    countShown: false
                    onClicked: reactionsModel.filter = ""
                }

                Repeater {
                    model: reactionsModel.emojis

                    ReactionBadge {
                        name: modelData.name
                        imageUrl: modelData.imageUrl
                        count: modelData.count
                        countShown: true
                        own: reactionsModel.filter === modelData.name
                        onClicked: reactionsModel.filter = modelData.name
                    }
                }
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                text: reactionsModel.errorText
            }

            Item {
                width: parent.width
                height: Theme.paddingSmall
            }
        }

        delegate: MemberDelegate {
            username: model.username
            fullName: model.fullName
            avatarUrl: model.avatarUrl
            emojiUrl: reactionsModel.filter.length === 0 ? model.emojiUrl : ""
            onClicked: page.showPerson(model.userId)
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !reactionsModel.busy
            text: qsTr("No reactions")
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: reactionsModel.busy && reactionsModel.count === 0
    }
}
