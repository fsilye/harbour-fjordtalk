// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    PostAttachment - one file attached to a chat message: a picture as the
    server's preview (sharp at the size shown; its thumbnail if there is no
    preview), anything else (or a picture that cannot be loaded) as an icon
    with its name, and below that its size and what a tap does: show it,
    save it, cancel that, or open it. A picture has that line only while it
    is being saved and after that; a tap on the picture itself shows it
    full size.

    Properties:
        file (var)      - { name, size (bytes, 0: unknown), kind, viewer (empty
                          when the app cannot show it), image (bool), width,
                          height (pixels, 0: unknown), thumbnail, preview
                          (urls) }, as PostsModel's "files" role gives them.
        download (var)  - { busy, received (bytes), path }, as in
                          FileDownloads' states; undefined when not saved.
        maxWidth (real) - the widest the attachment may get.

    Signals:
        clicked()        - the line below (or the icon and name).
        pictureClicked() - the picture.
        pressAndHold()   - the picture, held.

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

    // 0: the preview, 1: the thumbnail, 2: neither could be loaded.
    property int attempt: 0
    readonly property bool showPicture: file.image === true && attempt < 2
    // Pictures are loaded at most this wide, so they are sharp but not large.
    readonly property real largestPicture: Math.min(maxWidth, Theme.itemSizeHuge * 2.5)
    // Tall pictures are made narrower, so they fit on the screen.
    readonly property real pictureWidth: Math.min(largestPicture, 1.25 * largestPicture / aspect(),
                                                  Math.max(Theme.itemSizeExtraLarge, naturalWidth()))
    readonly property real textWidth: (showPicture ? pictureWidth : maxWidth) - texts.x

    signal clicked()
    signal pictureClicked()
    signal pressAndHold()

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

    function pictureSource() {
        if (!showPicture)
            return ""
        return attempt === 0 ? (file.preview || "") : (file.thumbnail || "")
    }

    // The picture's own width; small ones are not blown up.
    function naturalWidth() {
        if (file.width > 0)
            return file.width
        return picture.status === Image.Ready ? picture.implicitWidth : largestPicture
    }

    // Height per width: from what was loaded, else from the server's numbers.
    function aspect() {
        if (picture.status === Image.Ready && picture.implicitWidth > 0)
            return picture.implicitHeight / picture.implicitWidth
        return file.width > 0 && file.height > 0 ? file.height / file.width : 0.75
    }

    onFileChanged: attempt = 0
    width: showPicture ? pictureWidth : texts.x + texts.width
    height: showPicture ? picture.height + (details.visible ? details.height : 0)
                        : details.height

    Image {
        id: picture

        width: root.pictureWidth
        height: width * root.aspect()
        source: root.pictureSource()
        sourceSize.width: root.largestPicture
        fillMode: Image.PreserveAspectFit
        smooth: true
        asynchronous: true
        visible: root.showPicture
        onStatusChanged: if (status === Image.Error) root.attempt++

        Rectangle {
            anchors.fill: parent
            color: Theme.rgba(Theme.primaryColor, 0.1)
            visible: picture.status === Image.Loading
        }

        Rectangle {
            anchors.fill: parent
            color: Theme.rgba(Theme.highlightBackgroundColor, Theme.highlightBackgroundOpacity)
            visible: pictureArea.pressed && pictureArea.containsMouse
        }

        MouseArea {
            id: pictureArea

            anchors.fill: parent
            enabled: root.showPicture
            onClicked: root.pictureClicked()
            onPressAndHold: root.pressAndHold()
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
