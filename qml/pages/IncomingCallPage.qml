// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// A call that rings (0.50, mockup K3 of 2026-12-29): who calls, in which
// group, on which server, with Decline, Message and Answer. It shows
// calls.incoming and goes away by itself when that ends (the call ended,
// was answered or declined on another device).
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    readonly property var call: calls.incoming

    signal messageRequested(string channelId, string name, string type)

    objectName: "incomingCallPage"
    allowedOrientations: Orientation.All
    backNavigation: false

    // Nothing rings any more, and the app did not take the page away
    // because the page stack was busy.
    Timer {
        interval: 300
        repeat: true
        running: page.call.channelId === undefined && page.status === PageStatus.Active
        onTriggered: {
            if (!pageStack.busy)
                pageStack.pop()
        }
    }

    Column {
        anchors.centerIn: parent
        width: parent.width - 2 * Theme.horizontalPageMargin
        spacing: Theme.paddingLarge

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Call in FjordTalk")
            color: Theme.secondaryHighlightColor
        }

        CallPerson {
            width: parent.width
            name: page.call.callerName || ""
            avatarUrl: page.call.avatarUrl || ""
            pictureSize: Theme.itemSizeHuge * 1.4
            speaking: true
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: page.call.channelType === "G"
                  ? qsTr("is calling %1 · %2").arg(page.call.channelName || "").arg(page.call.server || "")
                  : qsTr("is calling you · %1").arg(page.call.server || "")
            color: Theme.highlightColor
        }

        Item {
            width: 1
            height: Theme.paddingLarge * 2
        }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: Theme.paddingLarge * 2

            Repeater {
                // Decline, Message, Answer, as in the mockup.
                model: [
                    { kind: "decline", color: "#d24b4e", icon: "image://theme/icon-m-call?#ffffff",
                      rotation: 135, text: qsTr("Decline") },
                    { kind: "message", color: Theme.rgba(Theme.highlightBackgroundColor, 0.4),
                      icon: "image://theme/icon-m-chat?" + Theme.primaryColor, rotation: 0,
                      text: qsTr("Message") },
                    { kind: "answer", color: "#3db887", icon: "image://theme/icon-m-call?#ffffff",
                      rotation: 0, text: qsTr("Answer") }
                ]

                Column {
                    spacing: Theme.paddingSmall

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: Theme.itemSizeLarge
                        height: width
                        radius: width / 2
                        color: area.pressed ? Qt.darker(modelData.color, 1.3) : modelData.color

                        Image {
                            anchors.centerIn: parent
                            source: modelData.icon
                            rotation: modelData.rotation
                        }

                        MouseArea {
                            id: area

                            anchors.fill: parent
                            onClicked: {
                                var call = page.call
                                if (modelData.kind === "answer") {
                                    calls.answerIncoming()
                                } else if (modelData.kind === "decline") {
                                    calls.declineIncoming()
                                } else {
                                    calls.declineIncoming()
                                    page.messageRequested(call.channelId, call.channelName,
                                                          call.channelType)
                                }
                            }
                        }
                    }

                    Label {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: modelData.text
                        font.pixelSize: Theme.fontSizeExtraSmall
                        color: Theme.secondaryColor
                    }
                }
            }
        }
    }
}
