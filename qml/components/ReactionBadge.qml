// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    ReactionBadge - one emoji reaction on a chat message: a small pill with
    the emoji picture and, when more than one person reacted with it, the
    count. The user's own reaction has a highlight border. It is drawn
    opaque, so it can lie over the edge of a chat bubble.

    Properties:
        name (string)    - the emoji's short name, shown when there is no
                           picture (e.g. a server's custom emoji).
        imageUrl (url)   - the emoji picture.
        count (int)      - how many reacted with it.
        own (bool)       - the user is one of them; also used for "chosen".
        text (string)    - shown instead of the emoji (e.g. "All").
        countShown (bool) - show the count; defaults to more than one.

    Signals:
        clicked()
        pressAndHold() - held: to see who reacted.

    Example:
        ReactionBadge { name: "thumbsup"; imageUrl: url; count: 3; own: true }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0
import "." // the FontScale singleton needs an explicit import

Rectangle {
    id: root

    property string name
    property string imageUrl
    property int count: 1
    property bool own
    property string text
    property bool countShown: count > 1

    readonly property real emojiSize: Theme.iconSizeSmall * Math.min(FontScale.factor, 1.4)

    signal clicked()
    signal pressAndHold()

    width: content.width + 2 * Theme.paddingSmall
    height: emojiSize + Theme.paddingSmall
    radius: height / 2
    color: Qt.tint(Theme.highlightDimmerColor, Theme.rgba(Theme.highlightBackgroundColor, 0.25))
    border.width: own ? 2 : 1
    border.color: own ? Theme.highlightColor : Theme.rgba(Theme.primaryColor, 0.2)

    Row {
        id: content

        anchors.centerIn: parent
        spacing: Theme.paddingSmall / 2

        Image {
            width: root.emojiSize
            height: width
            sourceSize.width: width
            sourceSize.height: height
            source: root.imageUrl
            asynchronous: true
            visible: root.imageUrl.length > 0 && root.text.length === 0
        }

        Label {
            anchors.verticalCenter: parent.verticalCenter
            text: root.text
            font.pixelSize: Theme.fontSizeExtraSmall
            font.bold: root.own
            color: root.own ? Theme.highlightColor : Theme.primaryColor
            visible: root.text.length > 0
        }

        Label {
            anchors.verticalCenter: parent.verticalCenter
            text: ":" + root.name + ":"
            font.pixelSize: Theme.fontSizeTiny
            color: Theme.primaryColor
            visible: root.imageUrl.length === 0 && root.text.length === 0
        }

        Label {
            anchors.verticalCenter: parent.verticalCenter
            text: root.count
            font.pixelSize: Theme.fontSizeExtraSmall
            font.bold: root.own
            color: root.own ? Theme.highlightColor : Theme.primaryColor
            visible: root.countShown
        }
    }

    MouseArea {
        anchors.fill: parent
        anchors.margins: -Theme.paddingSmall // easier to hit
        onClicked: root.clicked()
        onPressAndHold: root.pressAndHold()
    }
}
