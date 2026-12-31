// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The chats of one team, in the sections Drafts (with the start of the unsent
// message), Scheduled messages (tapping or holding one opens its menu: show
// the chat, delete it) and Unreads, then the user's categories as on their
// other devices: Favorites, their own, Public channels, Private channels and
// Direct messages. Tapping the header of a category collapses or opens it. Holding
// a chat opens its menu: favorite, mute, move to another category, leave a
// channel. Tapping one marks it as
// viewed and opens its chat history (ChatPage). The search field on top
// filters the chats by name (channelsModel.filter), all direct messages
// included; the search button next to it opens or closes the keyboard
// (SearchBar). It is in the list header, below the pulley menu, which has
// About me (AboutMePage), Saved messages (SavedMessagesPage), Search
// messages (SearchPage), Refresh, Browse
// channels (BrowseChannelsPage: join or create one) and New message
// (NewChatPage: a direct or group message with anyone). Below the
// search field is the way to the AI agents (AgentPage), when the server has
// any.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string teamId
    property string teamName
    // What is typed in the search bar (in the list header).
    property string searchText

    // The chat whose menu is open: { channelId, name, direct, muted, favorite }.
    property var menuChat: null

    // The scheduled message whose menu is open: { scheduledId, summary,
    // channelId, name, type }; channelId is empty when the chat is unknown.
    property var menuScheduled: null

    // The list is not scrolled down.
    readonly property bool atTop: listView.contentY <= listView.originY + Theme.itemSizeLarge

    signal closeSearchKeyboard()

    function openChat(channelId, channelName, channelType) {
        channelsModel.markViewed(channelId)
        pageStack.push(Qt.resolvedUrl("ChatPage.qml"),
                       { channelId: channelId, channelName: channelName, channelType: channelType,
                         teamId: teamId })
    }

    function startChat() {
        closeSearchKeyboard()
        pageStack.push(Qt.resolvedUrl("NewChatPage.qml"), { teamId: teamId })
    }

    function browseChannels() {
        closeSearchKeyboard()
        pageStack.push(Qt.resolvedUrl("BrowseChannelsPage.qml"), { teamId: teamId })
    }

    function openAgent() {
        closeSearchKeyboard()
        pageStack.push(Qt.resolvedUrl("AgentPage.qml"))
    }

    function agentText() {
        var llm = agentsModel.chosenLlm
        return agentsModel.chosenName + (llm.length > 0 ? " · " + llm : "")
    }

    function showChatMenu(channelId, name, type, muted) {
        closeSearchKeyboard()
        menuChat = { channelId: channelId, name: name, direct: type === "D" || type === "G",
                     muted: muted, favorite: chatCategories.isFavorite(channelId) }
        chatMenu.open()
    }

    function chatActions(chat) {
        if (!chat)
            return []
        var actions = [chat.muted ? qsTr("Unmute") : qsTr("Mute")]
        if (chatCategories.available())
            actions.push(chat.favorite ? qsTr("Remove from favorites") : qsTr("Add to favorites"),
                         qsTr("Move to category"))
        if (channelsModel.leavable(chat.channelId))
            actions.push(qsTr("Leave channel"))
        return actions
    }

    function runChatAction(index) {
        var chat = menuChat
        var action = chatActions(chat)[index]
        if (index === 0)
            channelsModel.setMuted(chat.channelId, !chat.muted)
        else if (action === qsTr("Leave channel"))
            leaveChannel(chat)
        else if (index === 1)
            chatCategories.toggleFavorite(chat.channelId, chat.direct)
        else
            pageStack.push(Qt.resolvedUrl("MoveToCategoryPage.qml"),
                           { channelId: chat.channelId, channelName: chat.name,
                             direct: chat.direct })
    }

    function leaveChannel(chat) {
        Remorse.popupAction(page, qsTr("Leaving %1").arg(chat.name),
                            function() { channelActions.leave(chat.channelId, chat.name) })
    }

    function showScheduledMenu(message) {
        closeSearchKeyboard()
        menuScheduled = message
        scheduledMenu.open()
    }

    function scheduledActions(message) {
        var actions = [qsTr("Delete scheduled message")]
        if (message && message.channelId.length > 0)
            actions.push(qsTr("Open the chat"))
        return actions
    }

    function runScheduledAction(index) {
        var message = menuScheduled
        if (index === 0)
            Remorse.popupAction(page, qsTr("Deleting the scheduled message"),
                                function() { scheduledPosts.remove(message.scheduledId) })
        else
            openChat(message.channelId, message.name, message.type)
    }

    objectName: "channelsPage" // ChannelInfoPage comes back here after a conversion
    allowedOrientations: Orientation.All
    Component.onCompleted: {
        channelsModel.load(teamId)
        agentsModel.load()
    }
    // Back from a chat: it is read now, so it leaves Unreads, and it may have
    // a draft now.
    onStatusChanged: {
        if (status === PageStatus.Active)
            channelsModel.reorder()
    }

    // Live: while the list is on screen and the app in front, the unread
    // counts and new chats are fetched every few seconds - at once when the
    // list or the app comes back.
    Timer {
        interval: 10000
        repeat: true
        triggeredOnStart: true
        running: page.status === PageStatus.Active && Qt.application.active
        onTriggered: channelsModel.refresh()
    }

    Timer {
        id: showTop

        interval: 1
        onTriggered: listView.positionViewAtBeginning()
    }

    SilicaListView {
        id: listView

        anchors.fill: parent
        model: channelsModel
        currentIndex: -1 // a current row takes the focus from the search field

        // The header is made once and kept when the model resets, so the
        // keyboard stays while the list filters.
        header: Column {
            width: listView.width

            PageHeader {
                title: page.teamName
                description: session.accountSiteName
            }

            SearchBar {
                id: searchBar

                width: parent.width
                placeholderText: qsTr("Search channels and people")
                onTextChanged: {
                    page.searchText = text
                    channelsModel.filter = text
                }

                Connections {
                    target: page
                    onCloseSearchKeyboard: searchBar.closeKeyboard()
                }
            }

            AgentDelegate {
                name: qsTr("Agents")
                detail: page.agentText()
                visible: agentsModel.count > 0 && page.searchText.length === 0
                // The list would else keep its place and hide the row.
                onVisibleChanged: {
                    if (visible && page.atTop)
                        showTop.restart()
                }
                onClicked: page.openAgent()
            }
        }

        PullDownMenu {
            busy: channelsModel.busy

            MenuItem {
                text: qsTr("About me")
                onClicked: pageStack.push(Qt.resolvedUrl("AboutMePage.qml"))
            }

            MenuItem {
                text: qsTr("Saved messages")
                onClicked: pageStack.push(Qt.resolvedUrl("SavedMessagesPage.qml"))
            }

            MenuItem {
                text: qsTr("Search messages")
                onClicked: pageStack.push(Qt.resolvedUrl("SearchPage.qml"),
                                          { teamId: page.teamId, teamName: page.teamName })
            }

            MenuItem {
                text: qsTr("Refresh")
                onClicked: channelsModel.load(page.teamId)
            }

            MenuItem {
                text: qsTr("Browse channels")
                onClicked: page.browseChannels()
            }

            MenuItem {
                text: qsTr("New message")
                onClicked: page.startChat()
            }
        }

        section {
            property: "section"
            // sectionCollapsed() is asked again when the arrangement changes.
            delegate: CategoryHeader {
                text: channelsModel.sectionTitle(section)
                collapsible: channelsModel.arrangement >= 0
                             && channelsModel.sectionCollapsible(section)
                collapsed: channelsModel.arrangement >= 0
                           && channelsModel.sectionCollapsed(section)
                onClicked: channelsModel.toggleSection(section)
            }
        }

        delegate: ChannelDelegate {
            function showMenu() {
                if (model.scheduledId.length > 0)
                    page.showScheduledMenu({ scheduledId: model.scheduledId, summary: model.draft,
                                             channelId: model.channelId, name: model.displayName,
                                             type: model.type })
                else
                    page.showChatMenu(model.channelId, model.displayName, model.type, model.muted)
            }

            displayName: model.displayName
            type: model.type
            avatarUrl: model.avatarUrl
            status: model.type === "D" && userStatuses.revision >= 0
                    ? userStatuses.track(model.partnerId) : ""
            callActive: calls.revision >= 0 && calls.inCall(model.channelId)
            subtitle: model.draft
            unreadCount: model.unreadCount
            mentionCount: model.mentionCount
            muted: model.muted
            placeholder: model.placeholder
            onPressAndHold: showMenu()
            onClicked: {
                if (model.scheduledId.length > 0) {
                    showMenu()
                    return
                }
                page.closeSearchKeyboard()
                page.openChat(model.channelId, model.displayName, model.type)
            }
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !channelsModel.busy && page.searchText.length > 0
            text: qsTr("No chats found")
            hintText: qsTr("No channel or direct message has a name with \"%1\".").arg(page.searchText)
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !channelsModel.busy && page.searchText.length === 0
            text: channelsModel.errorText.length > 0 ? qsTr("Could not load chats")
                                                     : qsTr("No chats")
            hintText: channelsModel.errorText.length > 0 ? channelsModel.errorText
                                                         : qsTr("You have not joined any channels in this team yet.")
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: channelsModel.busy && listView.count === 0
    }

    Connections {
        target: channelsModel
        onChangeFailed: Notices.show(qsTr("Could not save the change: %1").arg(message),
                                     Notice.Long)
    }

    // Also for a channel left on ChannelInfoPage.
    Connections {
        target: channelActions
        onLeft: {
            channelsModel.refresh()
            Notices.show(qsTr("You left %1").arg(displayName), Notice.Short)
        }
        onFailed: if (page.status === PageStatus.Active) Notices.show(message, Notice.Long)
    }

    Connections {
        target: scheduledPosts
        onRemoveFailed: Notices.show(qsTr("Could not delete the scheduled message: %1").arg(message),
                                     Notice.Long)
    }

    // The menu of a scheduled message.
    ActionSheet {
        id: scheduledMenu

        anchors.fill: parent
        title: page.menuScheduled ? page.menuScheduled.name : ""
        subtitle: page.menuScheduled ? page.menuScheduled.summary : ""
        actions: page.scheduledActions(page.menuScheduled)
        onTriggered: page.runScheduledAction(index)
    }

    // The menu of a chat that was held.
    ActionSheet {
        id: chatMenu

        anchors.fill: parent
        title: page.menuChat ? page.menuChat.name : ""
        actions: page.chatActions(page.menuChat)
        onTriggered: page.runChatAction(index)
    }
}
