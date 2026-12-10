// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// A custom status of the user's own: a text and an emoji (picked in the
// emoji picker; 💬 when none) and when it is cleared (ClearAfterBox,
// starting at duration). Accepting sets it (customStatus.setCustom).
// Opened from "Custom..." in About me's custom status menu.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Dialog {
    id: dialog

    property string emojiName
    property string duration
    property alias statusText: textField.text

    function pickEmoji() {
        var picker = pageStack.push(Qt.resolvedUrl("EmojiPickerPage.qml"))
        picker.picked.connect(function(text, name) { dialog.emojiName = name })
    }

    canAccept: textField.text.trim().length > 0 || emojiName.length > 0
    onAccepted: customStatus.setCustom(emojiName, textField.text, clearAfter.picked)

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingMedium

            DialogHeader {
                acceptText: qsTr("Set")
                title: qsTr("Custom status")
            }

            Row {
                width: parent.width

                IconButton {
                    id: emojiButton

                    anchors.verticalCenter: parent.verticalCenter
                    width: Theme.itemSizeMedium
                    icon.source: dialog.emojiName.length > 0 ? emojiModel.imageFor(dialog.emojiName)
                                                             : "image://theme/icon-m-add"
                    icon.width: Theme.iconSizeMedium
                    icon.height: Theme.iconSizeMedium
                    onClicked: dialog.pickEmoji()
                }

                TextField {
                    id: textField

                    width: parent.width - emojiButton.width
                    anchors.verticalCenter: parent.verticalCenter
                    label: qsTr("What is your status?")
                    placeholderText: qsTr("What is your status?")
                    EnterKey.iconSource: "image://theme/icon-m-enter-accept"
                    EnterKey.onClicked: {
                        if (dialog.canAccept)
                            dialog.accept()
                    }
                }
            }

            ParagraphLabel {
                text: qsTr("Tap the button on the left to choose an emoji.")
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryColor
            }

            ClearAfterBox {
                id: clearAfter

                keys: ["", "thirty_minutes", "one_hour", "four_hours", "today", "this_week"]
                key: dialog.duration
            }
        }
    }
}
