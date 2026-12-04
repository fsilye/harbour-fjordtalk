// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    PostAttachment - one file attached to a chat message: a picture as a
    thumbnail with rounded look, anything else (or a picture whose
    thumbnail cannot be loaded) as its file name with a symbol for videos.

    Properties:
        file (var)      - { name, image (bool), video (bool), thumbnail (url) },
                          as PostsModel's "files" role gives them.
        maxWidth (real) - the widest the attachment may get.

    Example:
        PostAttachment {
            file: { "name": "photo.jpg", "image": true, "thumbnail": url }
            maxWidth: Theme.itemSizeHuge * 3
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Item {
    id: root

    property var file: ({})
    property real maxWidth: Theme.itemSizeHuge * 3

    readonly property bool showPicture: file.image === true && picture.status !== Image.Error
    readonly property real pictureWidth: Math.min(maxWidth, Theme.itemSizeHuge * 2.5)

    width: showPicture ? pictureWidth : Math.min(nameLabel.implicitWidth, maxWidth)
    height: showPicture ? picture.height : nameLabel.height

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

    Label {
        id: nameLabel

        width: Math.min(implicitWidth, root.maxWidth)
        text: (root.file.video === true ? qsTr("Video: %1") : qsTr("File: %1"))
              .arg(root.file.name || qsTr("attachment"))
        truncationMode: TruncationMode.Fade
        font.pixelSize: Theme.fontSizeSmall
        font.italic: true
        color: Theme.highlightColor
        visible: !root.showPicture
    }
}
