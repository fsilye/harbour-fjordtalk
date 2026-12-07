// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    FileDelegate - a list row for one file or folder: an icon for its kind
    (picture, video, sound, PDF, text/Markdown, document, spreadsheet,
    presentation, archive, folder, other; Sailfish OS theme icons), its name,
    and a detail (who shared it, or its size) with its time. Emits ListItem's clicked() as usual.

    Properties:
        name (string)       - the file name.
        kind (string)       - as PostFile::kind, or "folder".
        detail (string)     - e.g. who shared it; may be empty.
        createdAt (date)    - when it was shared or changed.

    Example:
        FileDelegate {
            name: model.name
            kind: model.kind
            detail: model.author
            createdAt: model.createdAt
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0
import "." // the FontScale singleton needs an explicit import

ListItem {
    id: root

    property string name
    property string kind
    property string detail
    property date createdAt

    readonly property var icons: ({
        "image": "icon-m-file-image",
        "video": "icon-m-file-video",
        "audio": "icon-m-file-audio",
        "pdf": "icon-m-file-pdf",
        "text": "icon-m-file-note",
        "document": "icon-m-file-document",
        "spreadsheet": "icon-m-file-spreadsheet",
        "presentation": "icon-m-file-presentation",
        "archive": "icon-m-file-archive-folder",
        "folder": "icon-m-file-folder"
    })

    contentHeight: Math.max(Theme.itemSizeMedium, column.height + 2 * Theme.paddingSmall)

    Image {
        id: icon

        x: Theme.horizontalPageMargin
        width: Theme.iconSizeMedium * Math.min(FontScale.factor, 1.5)
        height: width
        anchors.verticalCenter: parent.verticalCenter
        sourceSize.width: width
        sourceSize.height: height
        source: "image://theme/" + (root.icons[root.kind] || "icon-m-file-other")
                + (root.highlighted ? "?" + Theme.highlightColor : "")
    }

    Column {
        id: column

        anchors {
            left: icon.right
            leftMargin: Theme.paddingMedium
            right: parent.right
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }

        Label {
            width: parent.width
            text: root.name
            truncationMode: TruncationMode.Fade
            color: root.highlighted ? Theme.highlightColor : Theme.primaryColor
        }

        Label {
            width: parent.width
            text: (root.detail.length > 0 ? root.detail + " · " : "")
                  + Format.formatDate(root.createdAt, Formatter.DurationElapsed)
            truncationMode: TruncationMode.Fade
            font.pixelSize: Theme.fontSizeExtraSmall
            color: root.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
        }
    }
}
