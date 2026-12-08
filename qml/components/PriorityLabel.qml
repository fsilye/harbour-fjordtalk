// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    PriorityLabel - the priority of a message as a small coloured label,
    "IMPORTANT" or "URGENT", in Mattermost's colours. Follows Mattermost
    Mobile (app/components/post_priority/post_priority_label.tsx,
    app/constants/post.ts, Copyright (c) 2015-present Mattermost, Inc.,
    Apache-2.0).

    Properties:
        priority (string) - "important", "urgent" or empty: not visible.

    Example:
        PriorityLabel { priority: "urgent" }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Rectangle {
    id: root

    property string priority
    readonly property bool urgent: priority === "urgent"

    width: label.width + 2 * Theme.paddingSmall
    height: label.height + Theme.paddingSmall / 2
    radius: Theme.paddingSmall / 2
    color: urgent ? "#d24b4e" : "#5d89ea"
    visible: priority.length > 0

    Label {
        id: label

        anchors.centerIn: parent
        text: root.urgent ? qsTr("URGENT") : qsTr("IMPORTANT")
        font.pixelSize: Theme.fontSizeTiny
        font.bold: true
        color: "white"
    }
}
