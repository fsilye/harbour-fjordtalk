// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Asks for the authenticator code when the server requires multi-factor
// authentication, then repeats the login with it.
import QtQuick 2.0
import Sailfish.Silica 1.0

Dialog {
    id: dialog

    property string loginId
    property string password

    allowedOrientations: Orientation.All
    canAccept: tokenField.text.length > 0
    onAccepted: session.login(loginId, password, tokenField.text)

    Column {
        width: parent.width
        spacing: Theme.paddingLarge

        DialogHeader {
            acceptText: qsTr("Verify")
        }

        Label {
            x: Theme.horizontalPageMargin
            width: parent.width - 2 * Theme.horizontalPageMargin
            text: qsTr("Multi-factor authentication")
            wrapMode: Text.Wrap
            color: Theme.highlightColor
            font.pixelSize: Theme.fontSizeLarge
        }

        Label {
            x: Theme.horizontalPageMargin
            width: parent.width - 2 * Theme.horizontalPageMargin
            text: qsTr("To complete the sign in process, please enter the code from your mobile device's authenticator app.")
            wrapMode: Text.Wrap
            color: Theme.secondaryHighlightColor
        }

        TextField {
            id: tokenField

            width: parent.width
            focus: true
            label: qsTr("MFA code")
            placeholderText: qsTr("MFA code")
            inputMethodHints: Qt.ImhDigitsOnly | Qt.ImhNoPredictiveText
            EnterKey.enabled: dialog.canAccept
            EnterKey.iconSource: "image://theme/icon-m-enter-accept"
            EnterKey.onClicked: dialog.accept()
        }
    }
}
