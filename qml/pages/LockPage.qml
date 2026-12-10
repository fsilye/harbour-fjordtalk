// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Over everything while the app is locked (AppLock, "appLock"); put on the
// stack and taken off by harbour-fjordtalk.qml as appLock.locked changes.
// There is no way back past it but the PIN. The padlock (HeroIcon "lock")
// is at the top; "Forgot the PIN code?" at the bottom of the screen, far
// from OK. A forgotten PIN logs out of every server and Nextcloud
// (AppLock::pinForgotten) and turns the lock off.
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
        id: flickable

        anchors.fill: parent
        // At least the page's height, so the bottom column sits at the
        // bottom of the screen, far from OK.
        contentHeight: Math.max(height, column.height + bottom.height + 3 * Theme.paddingLarge)

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingLarge

            HeroIcon {
                width: parent.width
                name: "lock"
                iconSize: 160 * Theme.pixelRatio
                iconTop: 2 * Theme.paddingLarge
                glow: false
            }

            PinPad {
                width: parent.width
                title: qsTr("Enter the PIN code for FjordTalk")
                errorText: page.errorText
                waitSeconds: appLock.waitSeconds
                onEntered: page.tryPin(pin)
            }
        }

        // "Forgot the PIN code?", then what it means and "Log out of all".
        Column {
            id: bottom

            y: flickable.contentHeight - height - 2 * Theme.paddingLarge
            width: parent.width
            spacing: Theme.paddingMedium

            Button {
                id: forgotButton

                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Forgot the PIN code?")
                onClicked: visible = false
            }

            ParagraphLabel {
                text: qsTr("The PIN code cannot be recovered. You can turn the lock off by logging out of all your servers and Nextcloud, and then log in again.")
                color: Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeSmall
                visible: !forgotButton.visible
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Log out of all")
                visible: !forgotButton.visible
                onClicked: page.forgetPin()
            }
        }

        VerticalScrollDecorator {}
    }
}
