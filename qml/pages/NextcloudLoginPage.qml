// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Logging in to Nextcloud (nextcloud) for Status from Nextcloud: the
// server's address and the OAuth2 client its administrator made, then the
// login itself in the web browser. The browser returns to FjordTalk through
// fjordtalk://nextcloud (UrlHandler); pasting that address is the fallback.
// Opened from Settings, and closes itself when the login is done.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    readonly property bool complete: serverField.text.trim().length > 0
                                     && clientField.text.trim().length > 0
                                     && secretField.text.trim().length > 0
    readonly property bool clipboardHasCallback: Clipboard.hasText
                                                 && nextcloud.isCallback(Clipboard.text)

    function openBrowser() {
        var url = nextcloud.loginUrl(serverField.text, clientField.text, secretField.text)
        if (url.length > 0)
            Qt.openUrlExternally(url)
    }

    function copyRedirectUrl() {
        Clipboard.text = nextcloud.redirectUrl
        Notices.show(qsTr("Copied"), Notice.Short)
    }

    allowedOrientations: Orientation.All
    // Not bindings: what the user types must stay.
    Component.onCompleted: {
        serverField.text = nextcloud.server
        clientField.text = nextcloud.clientId
        secretField.text = nextcloud.clientSecret
    }

    Connections {
        target: nextcloud
        onLoginFinished: {
            if (page.status === PageStatus.Active)
                pageStack.pop()
        }
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: qsTr("Log in to Nextcloud")
            }

            TextField {
                id: serverField

                width: parent.width
                label: qsTr("Nextcloud address")
                placeholderText: "cloud.example.com"
                inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase
                                  | Qt.ImhNoPredictiveText
                EnterKey.iconSource: "image://theme/icon-m-enter-next"
                EnterKey.onClicked: clientField.focus = true
            }

            TextField {
                id: clientField

                width: parent.width
                label: qsTr("Client ID")
                placeholderText: qsTr("Client ID")
                inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                EnterKey.iconSource: "image://theme/icon-m-enter-next"
                EnterKey.onClicked: secretField.focus = true
            }

            PasswordField {
                id: secretField

                width: parent.width
                label: qsTr("Client secret")
                placeholderText: qsTr("Client secret")
                EnterKey.iconSource: "image://theme/icon-m-enter-close"
                EnterKey.onClicked: focus = false
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                preferredWidth: Theme.buttonWidthLarge
                text: qsTr("Log in with the browser")
                enabled: page.complete && !nextcloud.busy
                onClicked: page.openBrowser()
            }

            BusyIndicator {
                anchors.horizontalCenter: parent.horizontalCenter
                size: BusyIndicatorSize.Medium
                running: nextcloud.busy
                visible: running
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: nextcloud.errorText
            }

            SectionHeader {
                text: qsTr("Client ID and secret")
            }

            ParagraphLabel {
                text: qsTr("An administrator of the Nextcloud server makes them once: Administration settings → Security → OAuth 2.0 clients → Add client, with the name FjordTalk and this redirection URI:")
                color: Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeSmall
            }

            ParagraphLabel {
                text: nextcloud.redirectUrl
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                preferredWidth: Theme.buttonWidthLarge
                text: qsTr("Copy redirection URI")
                onClicked: page.copyRedirectUrl()
            }

            SectionHeader {
                text: qsTr("Browser did not return?")
            }

            ParagraphLabel {
                text: qsTr("Copy the address the browser could not open (it starts with fjordtalk://) and tap Paste login link.")
                color: Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeSmall
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                preferredWidth: Theme.buttonWidthLarge
                text: qsTr("Paste login link")
                enabled: page.clipboardHasCallback && !nextcloud.busy
                onClicked: nextcloud.completeLogin(Clipboard.text)
            }
        }

        VerticalScrollDecorator {}
    }
}
