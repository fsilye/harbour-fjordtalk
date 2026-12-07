// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    ActionSheet - a menu that slides up from the bottom of the page over a
    dimmed background: a title (e.g. who wrote a message and its first
    words) and a list of actions. Tapping an action emits triggered(index)
    and closes it; tapping outside just closes it. Put it last in a page,
    filling the page, so it lies above everything else. When the actions do
    not fit (landscape, large text), it scrolls.

    Properties:
        title (string)     - the first line.
        subtitle (string)  - a second, quieter line; optional.
        actions (var)      - the action texts, e.g. [qsTr("Reply")].
        opened (bool, read-only)

    Signals:
        triggered(int index)

    Functions:
        open(), close()

    Example:
        ActionSheet {
            id: sheet
            anchors.fill: parent
            actions: [qsTr("Reply")]
            onTriggered: console.log(index)
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Item {
    id: root

    property string title
    property string subtitle
    property var actions: []
    readonly property bool opened: state === "open"
    // How far it has slid in, 0 to 1. Only this is animated: the panel's height
    // may still change while it opens, as the actions are new each time.
    property real shown

    signal triggered(int index)

    function open() {
        flickable.contentY = 0
        state = "open"
    }

    function close() {
        state = ""
    }

    visible: shown > 0
    z: 1000

    Rectangle {
        id: dim

        anchors.fill: parent
        color: Theme.rgba(Theme.highlightDimmerColor, 0.7)
        opacity: root.shown

        MouseArea {
            anchors.fill: parent
            onClicked: root.close()
        }
    }

    Rectangle {
        id: panel

        width: parent.width
        height: Math.min(flickable.contentHeight, root.height - Theme.itemSizeExtraSmall)
        y: root.height - height * root.shown
        color: Qt.tint(Theme.highlightDimmerColor, Theme.rgba(Theme.highlightBackgroundColor, 0.2))

        MouseArea {
            anchors.fill: parent // taps on the panel do not close it
        }

        Flickable {
            id: flickable

            anchors.fill: parent
            contentWidth: width
            contentHeight: column.height + 2 * Theme.paddingLarge
            clip: true
            interactive: contentHeight > height

            Column {
                id: column

                y: Theme.paddingLarge
                width: flickable.width

                Label {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    text: root.title
                    truncationMode: TruncationMode.Fade
                    font.pixelSize: Theme.fontSizeSmall
                    color: Theme.highlightColor
                }

                Label {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    text: root.subtitle
                    truncationMode: TruncationMode.Fade
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: Theme.secondaryColor
                    visible: text.length > 0
                }

                Item {
                    width: parent.width
                    height: Theme.paddingMedium
                }

                Repeater {
                    model: root.actions

                    BackgroundItem {
                        width: column.width
                        onClicked: {
                            root.close()
                            root.triggered(index)
                        }

                        Label {
                            x: Theme.horizontalPageMargin
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData
                            color: parent.highlighted ? Theme.highlightColor : Theme.primaryColor
                        }
                    }
                }
            }

            VerticalScrollDecorator { flickable: flickable }
        }
    }

    states: State {
        name: "open"
        PropertyChanges { target: root; shown: 1 }
    }

    transitions: Transition {
        NumberAnimation { properties: "shown"; duration: 200; easing.type: Easing.InOutQuad }
    }
}
