// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Turns the app lock on or off, or changes its PIN code (AppLock,
// "appLock"), from Settings. mode: "on" (a new PIN twice), "off" (the PIN)
// or "change" (the PIN, then a new one twice). Goes back when done.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property string mode: "on"
    // "current", "new" or "repeat".
    property string step: mode === "on" ? "new" : "current"
    property string currentPin
    property string newPin
    property string errorText

    function title() {
        switch (step) {
        case "current": return qsTr("Enter your PIN code")
        case "new": return qsTr("Choose a PIN code of 4 to 8 digits")
        default: return qsTr("Enter the new PIN code again")
        }
    }

    function take(pin) {
        errorText = ""
        if (step === "current")
            takeCurrent(pin)
        else if (step === "new")
            takeNew(pin)
        else
            takeRepeat(pin)
    }

    function takeCurrent(pin) {
        if (mode === "off" ? appLock.turnOff(pin) : appLock.check(pin)) {
            currentPin = pin
            finishOrGoOn("new")
            return
        }
        errorText = appLock.waitSeconds > 0 ? "" : qsTr("Wrong PIN code")
    }

    function takeNew(pin) {
        newPin = pin
        step = "repeat"
    }

    function takeRepeat(pin) {
        if (pin !== newPin) {
            errorText = qsTr("The PIN codes were not the same. Try again.")
            step = "new"
            return
        }
        var saved = mode === "on" ? appLock.turnOn(pin) : appLock.changePin(currentPin, pin)
        if (saved)
            finish()
        else
            errorText = qsTr("The PIN code could not be saved.")
    }

    function finishOrGoOn(next) {
        if (mode === "off")
            finish()
        else
            step = next
    }

    function finish() {
        Notices.show(mode === "on" ? qsTr("The app lock is on")
                     : mode === "off" ? qsTr("The app lock is off")
                     : qsTr("The PIN code is changed"), Notice.Short)
        pageStack.pop()
    }

    objectName: "pinCodePage"
    allowedOrientations: Orientation.All

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingLarge

            PageHeader {
                title: page.mode === "on" ? qsTr("Turn on the app lock")
                       : page.mode === "off" ? qsTr("Turn off the app lock")
                       : qsTr("Change PIN code")
            }

            PinPad {
                width: parent.width
                title: page.title()
                errorText: page.errorText
                waitSeconds: page.step === "current" ? appLock.waitSeconds : 0
                onEntered: page.take(pin)
            }
        }

        VerticalScrollDecorator {}
    }
}
