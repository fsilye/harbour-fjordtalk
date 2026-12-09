// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    SuggestionList - what can complete the word being written: people,
    channels, emojis or slash commands, one a row with a picture. As high as its rows, up to
    maximumHeight (it then scrolls), and nothing without rows. Place it over
    the page, right above the text box. Tapping a row does not take the
    focus, so the keyboard stays open. Grows with the system text size.

    Properties:
        model                 - rows with the roles kind ("agent", "person",
                                "everyone", "public", "private", "emoji" or
                                "command"),
                                title, detail and imageUrl (both may be empty).
        maximumHeight (real)

    Signals:
        chosen(int index) - a row was tapped. Do not change the model at once.

    Example:
        SuggestionList {
            anchors.bottom: input.top
            width: parent.width
            maximumHeight: input.y
            model: suggestions
            onChosen: input.complete(suggestions.pick(index))
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0
import "." // the FontScale singleton needs an explicit import

Rectangle {
    id: root

    property alias model: listView.model
    property real maximumHeight
    readonly property real rowHeight: Theme.itemSizeExtraSmall * FontScale.factor
    readonly property var icons: ({
        "person": "image://theme/icon-m-person",
        "everyone": "image://theme/icon-m-users",
        "public": "image://theme/icon-m-chat",
        "private": "image://theme/icon-m-device-lock",
        "command": "image://theme/icon-m-keyboard"
    })
    readonly property var pictured: ({ "emoji": true, "command": true })

    signal chosen(int index)

    height: Math.max(0, Math.min(listView.count * rowHeight, 4.5 * rowHeight, maximumHeight))
    color: Qt.tint(Theme.highlightDimmerColor, Theme.rgba(Theme.highlightBackgroundColor, 0.2))
    visible: height > 0

    ListView {
        id: listView

        anchors.fill: parent
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        delegate: BackgroundItem {
            id: row

            width: listView.width
            height: root.rowHeight
            onClicked: root.chosen(index)

            Item {
                id: picture

                readonly property bool custom: !!root.pictured[model.kind] && model.imageUrl.length > 0

                x: Theme.horizontalPageMargin
                width: root.rowHeight * 0.65
                height: width
                anchors.verticalCenter: parent.verticalCenter

                Avatar {
                    id: avatar

                    anchors.centerIn: parent
                    source: model.kind === "person" || model.kind === "agent"
                            ? model.imageUrl : ""
                    size: parent.width
                }

                HighlightImage {
                    anchors.fill: parent
                    source: root.icons[model.kind] || ""
                    sourceSize.width: width
                    sourceSize.height: height
                    highlighted: row.highlighted
                    visible: !avatar.ready && model.kind !== "agent" && !picture.custom
                }

                LineIcon {
                    anchors.fill: parent
                    name: "agent"
                    size: parent.width
                    highlighted: row.highlighted
                    visible: !avatar.ready && model.kind === "agent"
                }

                Image {
                    anchors.fill: parent
                    source: picture.custom ? model.imageUrl : ""
                    sourceSize.width: width
                    sourceSize.height: height
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                }
            }

            Label {
                id: title

                anchors {
                    left: picture.right
                    leftMargin: Theme.paddingMedium
                    verticalCenter: parent.verticalCenter
                }
                width: Math.min(implicitWidth, row.width - x - Theme.horizontalPageMargin)
                text: model.title
                textFormat: Text.PlainText
                truncationMode: TruncationMode.Fade
                font.pixelSize: Theme.fontSizeSmall
                color: row.highlighted ? Theme.highlightColor : Theme.primaryColor
            }

            Label {
                anchors {
                    left: title.right
                    leftMargin: Theme.paddingMedium
                    right: parent.right
                    rightMargin: Theme.horizontalPageMargin
                    baseline: title.baseline
                }
                text: model.detail
                textFormat: Text.PlainText
                truncationMode: TruncationMode.Fade
                font.pixelSize: Theme.fontSizeExtraSmall
                color: row.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
                visible: width > 0
            }
        }

        VerticalScrollDecorator {}
    }
}
