// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    StatusDot - a small dot for someone's status, to put in the bottom
    right corner of their picture: green Online, yellow Away, red Do Not
    Disturb. Nothing while they are offline or their status is not known. A
    ring in the page's colour keeps it apart from the picture.

    Properties:
        status (string)  - "online", "away", "dnd", "offline" or empty.
        target (Item)    - a sibling: the picture or icon to sit on, at its
                           bottom right corner. Without one, place the dot
                           yourself.
        size (real)      - width and height; defaults to a third of target.

    Example:
        StatusDot {
            target: avatar
            status: userStatuses.revision >= 0 ? userStatuses.track(userId) : ""
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Rectangle {
    id: root

    property string status
    property Item target: null
    property real size: target ? Math.max(Theme.paddingMedium, target.width * 0.32)
                               : Theme.paddingLarge

    // Mattermost's own colours, so the dots look as on the user's other devices.
    readonly property var colors: ({
        "online": "#3db887",
        "away": "#ffbc1f",
        "dnd": "#d24b4e"
    })

    width: size
    height: size
    radius: size / 2
    color: colors[status] || "transparent"
    border.width: Math.max(1, Math.round(size / 6))
    border.color: Theme.highlightDimmerColor
    visible: !!colors[status]

    x: target ? target.x + target.width - width * 0.85 : 0
    y: target ? target.y + target.height - height * 0.85 : 0
}
