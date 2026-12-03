// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    Avatar - a round profile picture thumbnail. It takes no space and
    shows nothing while there is no picture, so place it where an empty
    gap is acceptable, or check "ready" to show something else instead.

    Properties:
        source (url)  - the picture; empty for none.
        size (real)   - width and height; defaults to Theme.iconSizeSmall.
        ready (bool)  - read-only: the picture is loaded and shown.

    Example:
        Avatar {
            source: model.avatarUrl
            size: Theme.iconSizeMedium
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Image {
    id: root

    property real size: Theme.iconSizeSmall
    readonly property bool ready: status === Image.Ready

    width: ready ? size : 0
    height: ready ? size : 0
    sourceSize.width: size
    sourceSize.height: size
    fillMode: Image.PreserveAspectCrop
    asynchronous: true
    smooth: true
    visible: ready

    // Cuts the square picture into a circle.
    layer.enabled: ready
    layer.effect: ShaderEffect {
        fragmentShader: "
            varying highp vec2 qt_TexCoord0;
            uniform sampler2D source;
            uniform lowp float qt_Opacity;
            void main() {
                lowp vec4 color = texture2D(source, qt_TexCoord0);
                highp float edge = distance(qt_TexCoord0, vec2(0.5));
                gl_FragColor = color * qt_Opacity * (1.0 - smoothstep(0.47, 0.5, edge));
            }"
    }
}
