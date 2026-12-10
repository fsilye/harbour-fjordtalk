// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Over everything while the app is locked (AppLock, "appLock"); put on the
// stack and taken off by harbour-fjordtalk.qml as appLock.locked changes.
// There is no way back past it but the PIN. A forgotten PIN logs out of
// every server and Nextcloud (AppLock::pinForgotten) and turns the lock off.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string errorText

    function tryPin(pin) {
        if (appLock.unlock(pin))
            return
        errorText = appLock.waitSeconds > 0 ? "" : qsTr("Wrong PIN code")
    }

    function forgetPin() {
        Remorse.popupAction(page, qsTr("Logging out of all servers"), function() {
            appLock.forget()
        })
    }

    objectName: "lockPage"
    allowedOrientations: Orientation.All
    backNavigation: false

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingLarge

            Item {
                width: parent.width
                height: Theme.paddingLarge
            }

            HighlightImage {
                anchors.horizontalCenter: parent.horizontalCenter
                source: "image://theme/icon-m-device-lock"
            }

            PinPad {
                width: parent.width
                title: qsTr("Enter the PIN code for FjordTalk")
                errorText: page.errorText
                waitSeconds: appLock.waitSeconds
                onEntered: page.tryPin(pin)
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Forgot the PIN code?")
                onClicked: forgetDetails.visible = true
            }

            Column {
                id: forgetDetails

                width: parent.width
                spacing: Theme.paddingMedium
                visible: false

                ParagraphLabel {
                    text: qsTr("The PIN code cannot be recovered. You can turn the lock off by logging out of all your servers and Nextcloud, and then log in again.")
                    color: Theme.secondaryHighlightColor
                    font.pixelSize: Theme.fontSizeSmall
                }

                Button {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: qsTr("Log out of all")
                    onClicked: page.forgetPin()
                }
            }
        }

        VerticalScrollDecorator {}
    }
}
