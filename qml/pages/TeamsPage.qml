// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The teams the user belongs to. Tapping a team opens its chats.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    allowedOrientations: Orientation.All
    Component.onCompleted: teamsModel.reload()

    SilicaListView {
        id: listView

        anchors.fill: parent
        model: teamsModel

        header: Column {
            width: listView.width

            PageHeader {
                id: header

                title: qsTr("Teams")
                description: session.accountSiteName
            }

            // As the logo on the Add server page: 256 x 256, 128 below the
            // top, but without the glow.
            HeroIcon {
                width: parent.width
                name: "team"
                glow: false
                iconTop: Math.max(0, 128 * Theme.pixelRatio - header.height)
            }
        }

        PullDownMenu {
            busy: teamsModel.busy

            MenuItem {
                text: qsTr("About")
                onClicked: pageStack.push(Qt.resolvedUrl("AboutPage.qml"))
            }

            MenuItem {
                text: qsTr("About me")
                onClicked: pageStack.push(Qt.resolvedUrl("AboutMePage.qml"))
            }

            MenuItem {
                text: qsTr("Saved messages")
                onClicked: pageStack.push(Qt.resolvedUrl("SavedMessagesPage.qml"))
            }

            MenuItem {
                text: qsTr("Settings")
                onClicked: pageStack.push(Qt.resolvedUrl("SettingsPage.qml"))
            }

            MenuItem {
                text: qsTr("Add server")
                onClicked: pageStack.push(Qt.resolvedUrl("LoginPage.qml"), { adding: true })
            }

            MenuItem {
                text: qsTr("Log out")
                onClicked: Remorse.popupAction(page, qsTr("Logging out of %1").arg(session.accountSiteName),
                                               function() { session.logout() })
            }

            MenuItem {
                text: qsTr("Refresh")
                onClicked: teamsModel.reload()
            }
        }

        delegate: TeamDelegate {
            displayName: model.displayName
            description: model.description
            onClicked: pageStack.push(Qt.resolvedUrl("ChannelsPage.qml"),
                                      { teamId: model.teamId, teamName: model.displayName })
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !teamsModel.busy
            text: teamsModel.errorText.length > 0 ? qsTr("Could not load teams")
                                                  : qsTr("No teams")
            hintText: teamsModel.errorText.length > 0 ? teamsModel.errorText
                                                      : qsTr("You are not a member of any team yet.")
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: teamsModel.busy && listView.count === 0
    }

    PageHint {
        text: qsTr("Swipe back to Servers")
        visible: accounts.loggedInCount > 1 && listView.count < 3
    }
}
