// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Makes a public link to a file or folder in Nextcloud (nextcloudShare),
// with a password and an expiry as the server asks for or the user wants.
// The page stays until Nextcloud has made the link; linkCreated() then hands
// it over. Leaving before that makes no link.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string path
    property string name
    property string kind
    readonly property var expiryChoices: nextcloudShare.expiryChoices

    signal linkCreated(string url, string name)

    function expiryText(days) {
        return days === 0 ? qsTr("Never") : qsTr("After %n day(s)", "", days)
    }

    function create() {
        Qt.inputMethod.commit() // the word the keyboard holds back
        nextcloudShare.create(path, passwordField.text, expiryChoices[expiryBox.currentIndex])
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: nextcloudShare.prepare()
    Component.onDestruction: nextcloudShare.cancel()

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: page.kind === "folder" ? qsTr("Share folder") : qsTr("Share file")
                description: page.name
            }

            ParagraphLabel {
                text: page.kind === "folder"
                      ? qsTr("Everyone who has the link can see and download what is in the folder, also what you add later. They cannot change it.")
                      : qsTr("Everyone who has the link can see and download the file. They cannot change it.")
            }

            Column {
                width: parent.width
                visible: nextcloudShare.ready

                PasswordField {
                    id: passwordField

                    width: parent.width
                    label: nextcloudShare.passwordRequired ? qsTr("Password (required)")
                                                           : qsTr("Password (optional)")
                    placeholderText: label
                    EnterKey.iconSource: "image://theme/icon-m-enter-close"
                    EnterKey.onClicked: focus = false
                }

                ParagraphLabel {
                    text: qsTr("The password does not go into the message. Give it to the others in another way.")
                    font.pixelSize: Theme.fontSizeSmall
                    visible: passwordField.text.length > 0
                }

                ComboBox {
                    id: expiryBox

                    width: parent.width
                    label: qsTr("The link expires")
                    currentIndex: Math.max(0, page.expiryChoices.indexOf(nextcloudShare.defaultDays))

                    menu: ContextMenu {
                        Repeater {
                            model: page.expiryChoices

                            MenuItem {
                                text: page.expiryText(modelData)
                            }
                        }
                    }
                }
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: nextcloudShare.errorText
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                preferredWidth: Theme.buttonWidthLarge
                text: qsTr("Add link to message")
                enabled: nextcloudShare.ready && !nextcloudShare.busy
                         && (!nextcloudShare.passwordRequired || passwordField.text.length > 0)
                onClicked: page.create()
            }

            BusyIndicator {
                anchors.horizontalCenter: parent.horizontalCenter
                size: BusyIndicatorSize.Medium
                running: nextcloudShare.busy
                visible: running
            }
        }

        VerticalScrollDecorator {}
    }

    Connections {
        target: nextcloudShare
        onCreated: page.linkCreated(url, page.name)
    }
}
