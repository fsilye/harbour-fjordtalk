// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    Glow - a soft round light that fades out towards its edge, to put behind
    a logo or picture. Drawn by a small shader, so it needs no image.

    Properties:
        color (color)    - the light; defaults to Theme.highlightColor.
        strength (real)  - opacity in the middle, 0-1; defaults to 0.35.

    Example:
        Glow { anchors.centerIn: logo; width: logo.width * 1.8; height: width }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

ShaderEffect {
    property color color: Theme.highlightColor
    property real strength: 0.35

    fragmentShader: "
        varying highp vec2 qt_TexCoord0;
        uniform lowp vec4 color;
        uniform lowp float strength;
        uniform lowp float qt_Opacity;
        void main() {
            highp float d = distance(qt_TexCoord0, vec2(0.5)) * 2.0;
            lowp float fade = 1.0 - smoothstep(0.0, 1.0, d);
            gl_FragColor = color * fade * fade * strength * qt_Opacity;
        }"
}
