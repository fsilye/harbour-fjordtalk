// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Turns a group message into a private channel: the user picks the
// channel's name and the team it goes into (teamsModel, the active
// server's teams). Accepting starts channelConversion.convert(); the
// result is handled by ChannelInfoPage.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Dialog {
    id: dialog

    property string channelId
    property alias channelName: nameField.text

    canAccept: nameField.text.trim().length > 0 && teamBox.currentIndex >= 0
    onAccepted: channelConversion.convert(channelId, teamRepeater.itemAt(teamBox.currentIndex).teamId,
                                          nameField.text)
    Component.onCompleted: {
        if (teamsModel.count === 0)
            teamsModel.reload()
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingMedium

            DialogHeader {
                acceptText: qsTr("Convert")
            }

            ParagraphLabel {
                text: qsTr("The group message becomes a private channel. Everyone in it stays a member and keeps the messages. This cannot be undone.")
            }

            TextField {
                id: nameField

                width: parent.width
                label: qsTr("Channel name")
                placeholderText: qsTr("Channel name")
                EnterKey.iconSource: "image://theme/icon-m-enter-close"
                EnterKey.onClicked: focus = false
            }

            ComboBox {
                id: teamBox

                width: parent.width
                label: qsTr("Team")
                currentIndex: teamsModel.count > 0 ? 0 : -1

                menu: ContextMenu {
                    Repeater {
                        id: teamRepeater

                        model: teamsModel

                        MenuItem {
                            property string teamId: model.teamId

                            text: model.displayName
                        }
                    }
                }
            }
        }

        VerticalScrollDecorator {}
    }
}
