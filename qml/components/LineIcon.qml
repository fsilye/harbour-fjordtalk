// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    LineIcon - one of FjordTalk's own line icons (qml/images/icon-<name>.png,
    drawn by tools/render-glyphs.py in the style of the Sailfish OS icons).
    The white glyph is tinted like a system icon: Theme.primaryColor
    normally (dark in light ambiences), Theme.highlightColor when
    highlighted.

    Properties:
        name (string)      - "server" or "team".
        size (real)        - width and height; defaults to Theme.iconSizeMedium.
        highlighted (bool) - use the highlight color.

    Example:
        LineIcon { name: "server"; highlighted: listItem.highlighted }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

HighlightImage {
    id: root

    property string name
    property real size: Theme.iconSizeMedium

    width: size
    height: size
    sourceSize.width: size
    sourceSize.height: size
    source: name.length > 0 ? "../images/icon-" + name + ".png" : ""
    color: Theme.primaryColor
    highlightColor: Theme.highlightColor
}
