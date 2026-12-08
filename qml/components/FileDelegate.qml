// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    FileDelegate - a list row for one file or folder: an icon for its kind
    (FileIcon), its name, and a detail (who shared it, or its size) with its
    time. Emits ListItem's clicked() as usual.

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

ListItem {
    id: root

    property string name
    property string kind
    property string detail
    property date createdAt

    contentHeight: Math.max(Theme.itemSizeMedium, column.height + 2 * Theme.paddingSmall)

    FileIcon {
        id: icon

        x: Theme.horizontalPageMargin
        anchors.verticalCenter: parent.verticalCenter
        kind: root.kind
        highlighted: root.highlighted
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
