// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Unified Unreads: the unread chats of all servers the user is logged in
// to, in the sections Public channels, Private channels and Direct
// messages, each with its server and team. When turned on in Settings it is
// the first page, to the left of Servers and Teams. Tapping a chat opens it
// on its server (harbour-fjordtalk.qml, unifiedUnreads.openRequested).
// As the first page it always has the next home page (Servers with several
// servers, otherwise Teams) attached, so it can be swiped to - also after
// coming back to it, or after the cover opened it (pushed pages are gone
// once navigated back from). The pulley menu has the same.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    readonly property string nextPage: accounts.loggedInCount > 1 ? "ServersPage.qml"
                                                                  : "TeamsPage.qml"

    // The first page of the stack, not pushed on top by the cover. Asked
    // when needed: the stack changes after the page is created.
    function isFirst() {
        return !pageStack.previousPage(page)
    }

    function attachNext() {
        if (status === PageStatus.Active && isFirst() && !canNavigateForward)
            pageStack.pushAttached(Qt.resolvedUrl(nextPage))
    }

    objectName: "unifiedUnreadsPage" // harbour-fjordtalk.qml finds it for the cover
    allowedOrientations: Orientation.All
    onStatusChanged: {
        if (status !== PageStatus.Active)
            return
        unifiedUnreads.reload()
        attachTimer.restart()
    }

    // Deferred: while the stack is being rebuilt, this page is active only
    // for a moment before the next page is pushed on top.
    Timer {
        id: attachTimer

        interval: 0
        onTriggered: page.attachNext()
    }

    SilicaListView {
        id: listView

        anchors.fill: parent
        model: unifiedUnreads

        header: PageHeader {
            title: qsTr("Unreads")
            description: qsTr("All servers")
        }

        PullDownMenu {
            busy: unifiedUnreads.busy

            MenuItem {
                text: accounts.loggedInCount > 1 ? qsTr("Servers") : qsTr("Teams")
                visible: page.status === PageStatus.Active && page.isFirst()
                onClicked: {
                    page.attachNext()
                    pageStack.navigateForward()
                }
            }

            MenuItem {
                text: qsTr("Settings")
                onClicked: pageStack.push(Qt.resolvedUrl("SettingsPage.qml"))
            }

            MenuItem {
                text: qsTr("Refresh")
                onClicked: unifiedUnreads.reload()
            }
        }

        section {
            property: "section"
            delegate: SectionHeader {
                text: section
            }
        }

        delegate: ChannelDelegate {
            displayName: model.displayName
            type: model.type
            subtitle: model.place
            unreadCount: model.unreadCount
            mentionCount: model.mentionCount
            onClicked: unifiedUnreads.requestOpen(model.accountId, model.channelId)
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !unifiedUnreads.busy
            text: qsTr("No unread messages")
            hintText: qsTr("You are all caught up on all your servers.")
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: unifiedUnreads.busy && listView.count === 0
    }
}
