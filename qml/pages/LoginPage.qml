// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Server address, username/password and SSO buttons on one page. Which
// login methods are shown - and whether SSO opens in the web browser - comes
// from the server's client config, as in Mattermost Mobile. Saved servers
// the user is logged out of are listed below for a quick login. With
// adding: true it adds another server (from the pulley menus).
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property bool adding

    readonly property bool canLogIn: !session.busy && loginField.text.length > 0
                                     && passwordField.text.length > 0
    // Keeps the form in view when the system text size is Huge or Gigantic.
    readonly property bool showBranding: FontScale.category < FontScale.huge
    readonly property real buttonWidth: Math.min(page.width, page.height) * 0.6

    function logIn() {
        if (canLogIn)
            session.login(loginField.text, passwordField.text)
    }

    function connect() {
        if (serverField.address.length > 0 && !session.busy)
            session.connectToServer(serverField.address)
    }

    function useServer(address) {
        serverField.setAddress(address)
        session.connectToServer(address)
    }

    function startSso(provider) {
        var target = session.ssoInBrowser ? "BrowserLoginPage.qml" : "SsoPage.qml"
        pageStack.push(Qt.resolvedUrl(target),
                       { providerId: provider.id, providerLabel: provider.label })
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: {
        if (adding)
            session.beginAddServer()
        serverField.setAddress(session.serverUrl)
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingLarge

            PageHeader {
                id: header

                title: page.adding ? qsTr("Add server") : qsTr("Log in")
                description: session.siteName
            }

            // The app icon as the logo: 256 x 256, centred, 128 below the top
            // of the page - in Silica's scaled pixels, so it follows the
            // screen's density like the rest of the UI.
            AppBrand {
                width: parent.width
                logoSize: 256 * Theme.pixelRatio
                logoTop: Math.max(0, 128 * Theme.pixelRatio - header.height - column.spacing)
                subtitle: qsTr("Connect to a Mattermost server")
                visible: page.showBranding
            }

            ServerAddressField {
                id: serverField

                width: parent.width
                label: qsTr("Server address")
                onAccepted: page.connect()
            }

            PillButton {
                anchors.horizontalCenter: parent.horizontalCenter
                width: page.buttonWidth
                text: qsTr("Connect")
                enabled: serverField.address.length > 0 && !session.busy
                visible: !session.serverReady
                onClicked: page.connect()
            }

            ParagraphLabel {
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("You stay logged in to the servers you already have.")
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                visible: page.adding && session.loggedIn && !session.serverReady
            }

            Column {
                id: loginForm

                width: parent.width
                spacing: Theme.paddingMedium
                visible: session.serverReady && session.hasLoginForm

                TextField {
                    id: loginField

                    width: parent.width
                    text: session.lastLoginId
                    label: session.loginHint
                    placeholderText: session.loginHint
                    inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                    EnterKey.iconSource: "image://theme/icon-m-enter-next"
                    EnterKey.onClicked: passwordField.forceActiveFocus()
                }

                PasswordField {
                    id: passwordField

                    width: parent.width
                    EnterKey.enabled: page.canLogIn
                    EnterKey.iconSource: "image://theme/icon-m-enter-accept"
                    EnterKey.onClicked: page.logIn()
                }

                PillButton {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: page.buttonWidth
                    text: qsTr("Log in")
                    enabled: page.canLogIn
                    onClicked: page.logIn()
                }
            }

            OrSeparator {
                width: parent.width
                text: qsTr("or")
                visible: loginForm.visible && session.ssoProviders.length > 0
            }

            Repeater {
                model: session.serverReady ? session.ssoProviders : []

                PillButton {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: page.buttonWidth
                    text: qsTr("Log in with %1").arg(modelData.label)
                    enabled: !session.busy
                    onClicked: page.startSso(modelData)
                }
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: session.errorText
            }

            SectionHeader {
                text: qsTr("Saved servers")
                visible: savedList.count > 0
            }

            Repeater {
                id: savedList

                model: savedServers

                ServerDelegate {
                    id: savedServer

                    width: column.width
                    displayName: model.displayName
                    server: model.server
                    username: model.username
                    active: model.server === session.serverUrl

                    function forget() {
                        var accountId = model.accountId
                        remorseAction(qsTr("Removing"), function() { accounts.remove(accountId) })
                    }

                    menu: Component {
                        ContextMenu {
                            MenuItem {
                                text: qsTr("Remove")
                                onClicked: savedServer.forget()
                            }
                        }
                    }
                    onClicked: page.useServer(model.server)
                }
            }
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: session.busy
    }

    // A saved server was picked, or the session moved to another server.
    Connections {
        target: session
        onServerChanged: serverField.setAddress(session.serverUrl)
    }

    Connections {
        target: session
        onMfaRequired: pageStack.push(Qt.resolvedUrl("MfaDialog.qml"),
                                      { loginId: loginField.text, password: passwordField.text })
    }
}
