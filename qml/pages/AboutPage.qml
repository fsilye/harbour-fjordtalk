// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// What FjordTalk is, its version, where it comes from and its license.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    readonly property string repoUrl: "https://github.com/fsilye/harbour-fjordtalk"

    allowedOrientations: Orientation.All

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingLarge

            PageHeader {
                title: qsTr("About")
            }

            Image {
                width: Theme.itemSizeHuge * Math.min(FontScale.factor, 1.5)
                height: width
                anchors.horizontalCenter: parent.horizontalCenter
                source: "../images/logo.png"
                sourceSize.width: width
                sourceSize.height: height
            }

            Column {
                width: parent.width

                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "FjordTalk"
                    color: Theme.highlightColor
                    font.pixelSize: Theme.fontSizeExtraLarge
                }

                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: qsTr("Version %1").arg(appVersion)
                    color: Theme.secondaryHighlightColor
                }
            }

            ParagraphLabel {
                text: qsTr("A Mattermost client for Sailfish OS, based on the official Mattermost Mobile app.")
            }

            SectionHeader {
                text: qsTr("Account")
                visible: session.loggedIn
            }

            DetailItem {
                label: qsTr("Server")
                value: session.accountServer
                visible: session.loggedIn
            }

            DetailItem {
                label: qsTr("User")
                value: "@" + session.userName
                visible: session.loggedIn
            }

            SectionHeader {
                text: qsTr("License")
            }

            ParagraphLabel {
                text: qsTr("FjordTalk is free software under the Apache License 2.0, the same license as Mattermost Mobile (Copyright © 2015-present Mattermost, Inc.).")
            }

            ParagraphLabel {
                text: qsTr("Mattermost is a trademark of Mattermost, Inc. FjordTalk is an independent project and is not affiliated with or endorsed by Mattermost, Inc.")
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
            }

            SectionHeader {
                text: qsTr("Development")
            }

            ParagraphLabel {
                text: qsTr("Made by Frank Paul Silye, developed with Claude (AI).")
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                preferredWidth: Theme.buttonWidthLarge
                text: qsTr("Source code")
                onClicked: Qt.openUrlExternally(page.repoUrl)
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                preferredWidth: Theme.buttonWidthLarge
                text: qsTr("Report a problem")
                onClicked: Qt.openUrlExternally(page.repoUrl + "/issues")
            }
        }

        VerticalScrollDecorator {}
    }
}
