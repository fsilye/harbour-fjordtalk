// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    AttachmentStrip - a row of small thumbnails for the files that will go
    with the next chat message. Pictures show themselves, videos and other
    files their name. A busy indicator turns while a file uploads; a failed
    one is marked. Each has a remove button. Scrolls sideways when full.

    Properties:
        model - a list model with the roles key (int), name, url (of
                the picture), image, video, uploaded and failed (bool), such as
                AttachmentQueue.

    Signals:
        removeRequested(int key)

    Example:
        AttachmentStrip {
            width: parent.width
            model: attachments
            onRemoveRequested: attachments.remove(key)
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0
import "." // the FontScale singleton needs an explicit import

SilicaListView {
    id: root

    readonly property real thumbSize: Theme.itemSizeLarge * Math.min(FontScale.factor, 1.4)

    signal removeRequested(int key)

    height: thumbSize + 2 * Theme.paddingSmall
    orientation: ListView.Horizontal
    spacing: Theme.paddingSmall
    leftMargin: Theme.horizontalPageMargin
    rightMargin: Theme.horizontalPageMargin
    clip: true

    delegate: Item {
        width: root.thumbSize
        height: root.height

        Rectangle {
            id: frame

            y: Theme.paddingSmall
            width: root.thumbSize
            height: width
            radius: Theme.paddingSmall
            color: Theme.rgba(Theme.primaryColor, 0.1)
            border.color: Theme.errorColor
            border.width: model.failed ? 2 : 0
            clip: true

            Image {
                id: picture

                anchors.fill: parent
                source: model.image ? model.url : ""
                sourceSize.width: width
                sourceSize.height: height
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                opacity: model.uploaded ? 1.0 : 0.6
            }

            Label {
                anchors.fill: parent
                anchors.margins: Theme.paddingSmall
                text: (model.video ? "▶ " : "") + model.name
                wrapMode: Text.WrapAnywhere
                maximumLineCount: 3
                elide: Text.ElideRight
                font.pixelSize: Theme.fontSizeTiny
                color: Theme.primaryColor
                visible: picture.status !== Image.Ready
            }

            BusyIndicator {
                anchors.centerIn: parent
                size: BusyIndicatorSize.Small
                running: !model.uploaded && !model.failed
            }
        }

        MouseArea {
            width: Theme.iconSizeSmallPlus
            height: width
            anchors.top: frame.top
            anchors.right: frame.right
            onClicked: root.removeRequested(model.key)

            Rectangle {
                anchors.centerIn: parent
                width: parent.width * 0.75
                height: width
                radius: width / 2
                color: Theme.rgba(Theme.highlightDimmerColor, 0.8)

                Label {
                    anchors.centerIn: parent
                    text: "×"
                    font.pixelSize: Theme.fontSizeSmall
                    font.bold: true
                    color: Theme.primaryColor
                }
            }
        }
    }
}
