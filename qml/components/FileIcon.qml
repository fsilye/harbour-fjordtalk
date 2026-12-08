// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    FileIcon - the Sailfish OS theme icon for a kind of file.

    Properties:
        kind (string)      - as PostFile::kind, or "folder".
        highlighted (bool) - in the highlight color.

    Example:
        FileIcon { kind: "pdf" }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0
import "." // the FontScale singleton needs an explicit import

Image {
    id: root

    property string kind
    property bool highlighted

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
        "rpm": "icon-m-file-rpm",
        "apk": "icon-m-file-apk",
        "folder": "icon-m-file-folder"
    })

    width: Theme.iconSizeMedium * Math.min(FontScale.factor, 1.5)
    height: width
    sourceSize.width: width
    sourceSize.height: height
    source: "image://theme/" + (icons[kind] || "icon-m-file-other")
            + (highlighted ? "?" + Theme.highlightColor : "")
}
