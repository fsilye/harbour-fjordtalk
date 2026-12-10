// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    PinPad - a PIN code entry: a title, a dot for each digit typed, a line
    for errors, the number keys (Silica Keypad), a key to erase the last
    digit and a button to send the PIN. Up to 8 digits.

    Properties:
        title (string)     - what to enter, above the dots.
        errorText (string) - shown under the dots while not empty.
        pin (string)       - the digits typed so far (read-only for users).
        ready (bool)       - whether OK may be pressed; defaults to 4 or more
                             digits.
        waitSeconds (int)  - after too many wrong tries: the seconds until
                             the next try, shown instead of errorText; OK
                             is off meanwhile.

    Signals:
        entered(string pin) - OK was pressed; the digits are then cleared.

    Example:
        PinPad {
            width: parent.width
            title: qsTr("Enter the PIN code")
            onEntered: appLock.unlock(pin)
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Column {
    id: root

    property string title
    property string errorText
    property string pin
    property bool ready: pin.length >= 4
    property int waitSeconds
    readonly property int maximumLength: 8

    signal entered(string pin)

    function type(digit) {
        if (pin.length < maximumLength)
            pin += digit
    }

    function erase() {
        pin = pin.slice(0, -1)
    }

    function send() {
        var typed = pin
        pin = ""
        entered(typed)
    }

    spacing: Theme.paddingLarge

    Label {
        x: Theme.horizontalPageMargin
        width: parent.width - 2 * x
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        color: Theme.highlightColor
        font.pixelSize: Theme.fontSizeLarge
        text: root.title
    }

    Item {
        width: parent.width
        height: Theme.itemSizeSmall

        Label {
            id: dots

            anchors.centerIn: parent
            font.pixelSize: Theme.fontSizeExtraLarge * 0.72
            font.letterSpacing: Theme.paddingSmall
            color: Theme.primaryColor
            text: Array(root.pin.length + 1).join("●")
        }

        IconButton {
            anchors {
                right: parent.right
                rightMargin: Theme.horizontalPageMargin
                verticalCenter: parent.verticalCenter
            }
            icon.source: "image://theme/icon-m-clear"
            enabled: root.pin.length > 0
            onClicked: root.erase()
        }
    }

    ErrorLabel {
        x: Theme.horizontalPageMargin
        width: parent.width - 2 * x
        text: root.waitSeconds > 0
              ? qsTr("Too many wrong tries. Try again in %n second(s).", "", root.waitSeconds)
              : root.errorText
    }

    Keypad {
        width: parent.width
        symbolsVisible: false
        vanityDialNumbersVisible: false
        onClicked: root.type(number)
    }

    Button {
        anchors.horizontalCenter: parent.horizontalCenter
        preferredWidth: Theme.buttonWidthMedium
        text: qsTr("OK")
        enabled: root.ready && root.waitSeconds === 0
        onClicked: root.send()
    }
}
