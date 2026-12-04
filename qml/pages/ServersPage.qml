// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The servers the user is logged in to, when there are several. It lies to
// the left of the Teams page: swipe back from Teams to pick another server.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    allowedOrientations: Orientation.All

    SilicaListView {
        id: listView

        anchors.fill: parent
        model: loggedInServers

        header: Column {
            width: listView.width

            PageHeader {
                id: header

                title: qsTr("Servers")
                description: qsTr("%1 logged in").arg(accounts.loggedInCount)
            }

            // As the logo on the Add server page: 256 x 256, 128 below the
            // top, but without the glow.
            HeroIcon {
                width: parent.width
                name: "server"
                glow: false
                iconTop: Math.max(0, 128 * Theme.pixelRatio - header.height)
            }
        }

        PullDownMenu {
            MenuItem {
                text: qsTr("About")
                onClicked: pageStack.push(Qt.resolvedUrl("AboutPage.qml"))
            }

            MenuItem {
                text: qsTr("Settings")
                onClicked: pageStack.push(Qt.resolvedUrl("SettingsPage.qml"))
            }

            MenuItem {
                text: qsTr("Add server")
                onClicked: pageStack.push(Qt.resolvedUrl("LoginPage.qml"), { adding: true })
            }
        }

        delegate: ServerDelegate {
            id: delegate

            displayName: model.displayName
            server: model.server
            username: model.username
            active: model.active

            function logOut() {
                var accountId = model.accountId
                remorseAction(qsTr("Logging out"), function() { session.logoutAccount(accountId) })
            }

            menu: Component {
                ContextMenu {
                    MenuItem {
                        text: qsTr("Log out")
                        onClicked: delegate.logOut()
                    }
                }
            }
            // The server in use only needs its Teams page again.
            onClicked: model.active ? pageStack.push(Qt.resolvedUrl("TeamsPage.qml"))
                                    : session.switchTo(model.accountId)
        }

        VerticalScrollDecorator {}
    }

    PageHint {
        text: qsTr("Tap a server to chat there")
    }
}
