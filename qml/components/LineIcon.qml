// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    LineIcon - one of FjordTalk's own line icons (qml/images/icon-<name>.png,
    drawn by tools/render-glyphs.py in the style of the Sailfish OS icons).
    The white glyph is tinted by a small shader: Theme.primaryColor normally
    (dark in light ambiences), Theme.highlightColor when highlighted, or any
    color set in "color" / "highlightColor".

    Properties:
        name (string)           - "server", "team", "agent", ...; see qml/images.
        size (real)             - width and height; defaults to Theme.iconSizeMedium.
        highlighted (bool)      - use highlightColor.
        color (color)           - normal tint; defaults to Theme.primaryColor.
        highlightColor (color)  - highlighted tint; defaults to Theme.highlightColor.

    Example:
        LineIcon { name: "server"; highlighted: listItem.highlighted }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Image {
    id: root

    property string name
    property real size: Theme.iconSizeMedium
    property bool highlighted
    property color color: Theme.primaryColor
    property color highlightColor: Theme.highlightColor

    width: size
    height: size
    sourceSize.width: size
    sourceSize.height: size
    source: name.length > 0 ? "../images/icon-" + name + ".png" : ""
    smooth: true

    layer.enabled: true
    layer.effect: ShaderEffect {
        property color tint: root.highlighted ? root.highlightColor : root.color

        fragmentShader: "
            varying highp vec2 qt_TexCoord0;
            uniform sampler2D source;
            uniform lowp vec4 tint;
            uniform lowp float qt_Opacity;
            void main() {
                gl_FragColor = tint * texture2D(source, qt_TexCoord0).a * qt_Opacity;
            }"
    }
}
