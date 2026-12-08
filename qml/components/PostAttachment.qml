// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    PostAttachment - one file attached to a chat message: a picture as a
    thumbnail, anything else (or a picture whose thumbnail cannot be loaded)
    as an icon with its name, and below that its size and what a tap does:
    show it, save it, cancel that, or open it. A picture has that line only while it
    is being saved and after that; the picture itself takes no taps.

    Properties:
        file (var)      - { name, size (bytes, 0: unknown), kind, viewer (empty
                          when the app cannot show it), image (bool),
                          thumbnail (url) }, as PostsModel's "files" role
                          gives them.
        download (var)  - { busy, received (bytes), path }, as in
                          FileDownloads' states; undefined when not saved.
        maxWidth (real) - the widest the attachment may get.

    Signals:
        clicked()

    Example:
        PostAttachment {
            file: { "name": "app.rpm", "size": 120000, "kind": "rpm" }
            maxWidth: Theme.itemSizeHuge * 3
            onClicked: console.log("save it")
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Item {
    id: root

    property var file: ({})
    property var download
    property real maxWidth: Theme.itemSizeHuge * 3

    readonly property bool showPicture: file.image === true && picture.status !== Image.Error
    readonly property real pictureWidth: Math.min(maxWidth, Theme.itemSizeHuge * 2.5)
    readonly property real textWidth: (showPicture ? pictureWidth : maxWidth) - texts.x

    signal clicked()

    function statusText() {
        if (download && download.busy)
            return qsTr("Saving: %1 · tap to cancel").arg(progressText())
        if (download)
            return file.viewer ? qsTr("In Downloads · tap to read")
                               : qsTr("In Downloads · tap to open")
        if (!(file.size > 0))
            return file.viewer ? qsTr("Tap to read") : qsTr("Tap to save")
        return (file.viewer ? qsTr("%1 · tap to read") : qsTr("%1 · tap to save"))
            .arg(Format.formatFileSize(file.size))
    }

    function progressText() {
        return file.size > 0 ? Math.min(100, Math.floor(100 * download.received / file.size)) + " %"
                             : Format.formatFileSize(download.received)
    }

    width: showPicture ? pictureWidth : texts.x + texts.width
    height: showPicture ? picture.height + (details.visible ? details.height : 0)
                        : details.height

    Image {
        id: picture

        width: root.pictureWidth
        height: status === Image.Ready && sourceSize.width > 0
                ? width * sourceSize.height / sourceSize.width : width * 0.75
        source: root.file.image === true ? root.file.thumbnail : ""
        fillMode: Image.PreserveAspectFit
        asynchronous: true
        visible: root.showPicture

        Rectangle {
            anchors.fill: parent
            color: Theme.rgba(Theme.primaryColor, 0.1)
            visible: picture.status === Image.Loading
        }
    }

    MouseArea {
        id: details

        y: root.showPicture ? picture.height : 0
        width: root.width
        height: Math.max(icon.visible ? icon.height : 0, texts.height) + 2 * Theme.paddingSmall
        visible: !root.showPicture || root.download !== undefined
        onClicked: root.clicked()

        FileIcon {
            id: icon

            anchors.verticalCenter: parent.verticalCenter
            kind: root.file.kind || "other"
            highlighted: details.pressed
            visible: !root.showPicture
        }

        Column {
            id: texts

            x: icon.visible ? icon.width + Theme.paddingMedium : 0
            width: Math.max(nameLabel.visible ? nameLabel.width : 0, statusLabel.width)
            anchors.verticalCenter: parent.verticalCenter

            Label {
                id: nameLabel

                width: Math.min(implicitWidth, root.textWidth)
                text: root.file.name || qsTr("attachment")
                textFormat: Text.PlainText
                wrapMode: Text.WrapAnywhere
                maximumLineCount: 3
                elide: Text.ElideMiddle
                font.pixelSize: Theme.fontSizeSmall
                color: details.pressed ? Theme.highlightColor : Theme.primaryColor
                visible: !root.showPicture
            }

            Label {
                id: statusLabel

                width: Math.min(implicitWidth, root.textWidth)
                text: root.statusText()
                truncationMode: TruncationMode.Fade
                font.pixelSize: Theme.fontSizeExtraSmall
                color: details.pressed ? Theme.secondaryHighlightColor : Theme.secondaryColor
            }
        }
    }
}
