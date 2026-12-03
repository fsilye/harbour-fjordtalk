// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// SSO in the Sailfish OS web browser, like Mattermost Mobile does when the
// server sets MobileExternalBrowser. The browser returns to FjordTalk through
// mmauth://callback (see UrlHandler); pasting that address is the fallback.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string providerId
    property string providerLabel
    property string loginUrl
    readonly property bool clipboardHasCallback: Clipboard.hasText
                                                 && session.isSsoCallback(Clipboard.text)

    function openBrowser() {
        Qt.openUrlExternally(loginUrl)
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: {
        loginUrl = session.ssoLoginUrl(providerId)
        openBrowser()
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingLarge

            PageHeader {
                title: qsTr("Log in with %1").arg(page.providerLabel)
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("Complete the login in the web browser. FjordTalk continues by itself when you are done.")
                wrapMode: Text.Wrap
                color: Theme.highlightColor
            }

            BusyIndicator {
                anchors.horizontalCenter: parent.horizontalCenter
                size: BusyIndicatorSize.Medium
                running: session.errorText.length === 0
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: session.errorText
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                preferredWidth: Theme.buttonWidthLarge
                text: qsTr("Open browser again")
                enabled: !session.busy
                onClicked: page.openBrowser()
            }

            SectionHeader {
                text: qsTr("Browser did not return?")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("Copy the address the browser could not open (it starts with mmauth://) and tap Paste login link.")
                wrapMode: Text.Wrap
                color: Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeSmall
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                preferredWidth: Theme.buttonWidthLarge
                text: qsTr("Paste login link")
                enabled: page.clipboardHasCallback && !session.busy
                onClicked: session.completeSso(Clipboard.text)
            }
        }

        VerticalScrollDecorator {}
    }
}
