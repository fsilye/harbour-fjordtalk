// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Shows a picture from a chat on the whole screen: first the server's
// preview, then the file itself when it has been loaded. Pinch or tap twice
// to zoom, drag to look around. Pull down to save it to Downloads or open
// it in another app; a tap shows or hides its name.
import QtQuick 2.5
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property var file: ({}) // as in PostsModel's "files" role
    // How much larger than fitted to the screen it may get.
    readonly property real maxZoom: 4
    // The file itself is loaded at most this large on its longest side.
    readonly property int maxPixels: 4096
    property real zoom: 1
    property real zoomAtStart: 1
    property bool showName: true
    readonly property var download: fileDownloads.states[file.id]
    readonly property bool failed: original.status === Image.Error
                                   && preview.status === Image.Error
    readonly property Image shown: original.status === Image.Ready ? original : preview
    readonly property real fittedWidth: Math.min(flick.width, flick.height / aspect(),
                                                 2 * Math.max(naturalWidth(), Theme.itemSizeHuge))

    // Height per width of what is shown, else from the server's numbers.
    function aspect() {
        if (shown.status === Image.Ready && shown.implicitWidth > 0)
            return shown.implicitHeight / shown.implicitWidth
        return file.width > 0 && file.height > 0 ? file.height / file.width : 1
    }

    function naturalWidth() {
        if (file.width > 0)
            return file.width
        return original.status === Image.Ready ? original.implicitWidth : flick.width
    }

    // Zooms around a point of the content, which stays where it is.
    function zoomTo(value, center) {
        var before = zoom
        zoom = Math.max(1, Math.min(maxZoom, value))
        var factor = zoom / before
        flick.contentX = center.x * factor - (center.x - flick.contentX)
        flick.contentY = center.y * factor - (center.y - flick.contentY)
    }

    function toggleZoom(center) {
        zoomTo(zoom > 1 ? 1 : 2.5, center)
        flick.returnToBounds()
    }

    // The longest side of the file, when it is larger than maxPixels.
    function limit(side, other) {
        return side > maxPixels && side >= other ? maxPixels : 0
    }

    allowedOrientations: Orientation.All
    onOrientationChanged: zoom = 1

    Rectangle {
        anchors.fill: parent
        color: "black"
    }

    SilicaFlickable {
        id: flick

        anchors.fill: parent
        contentWidth: Math.max(width, view.width)
        contentHeight: Math.max(height, view.height)
        flickableDirection: Flickable.HorizontalAndVerticalFlick

        PullDownMenu {
            visible: page.zoom === 1 && page.file.id !== undefined

            MenuItem {
                text: qsTr("Open in another app")
                visible: !!page.download && !page.download.busy
                onClicked: fileDownloads.open(page.file.id)
            }

            MenuItem {
                text: page.download && page.download.busy ? qsTr("Saving...")
                                                          : qsTr("Save to Downloads")
                enabled: !page.download
                visible: !page.download || page.download.busy
                onClicked: fileDownloads.save(page.file.id, page.file.name, page.file.size)
            }
        }

        PinchArea {
            width: flick.contentWidth
            height: flick.contentHeight
            enabled: !page.failed
            onPinchStarted: page.zoomAtStart = page.zoom
            onPinchUpdated: page.zoomTo(page.zoomAtStart * pinch.scale, pinch.center)
            onPinchFinished: flick.returnToBounds()

            MouseArea {
                anchors.fill: parent
                onClicked: tapTimer.restart()
                onDoubleClicked: {
                    tapTimer.stop()
                    page.toggleZoom(Qt.point(mouse.x, mouse.y))
                }
            }
        }

        // One tap shows or hides the name, unless a second one follows.
        Timer {
            id: tapTimer

            interval: 300
            onTriggered: page.showName = !page.showName
        }

        Item {
            id: view

            x: (flick.contentWidth - width) / 2
            y: (flick.contentHeight - height) / 2
            width: page.fittedWidth * page.zoom
            height: width * page.aspect()

            Image {
                id: preview

                anchors.fill: parent
                source: page.file.preview || ""
                sourceSize.width: Math.max(Screen.width, Screen.height)
                fillMode: Image.PreserveAspectFit
                asynchronous: true
                visible: original.status !== Image.Ready
            }

            Image {
                id: original

                anchors.fill: parent
                source: page.file.original || ""
                sourceSize.width: page.limit(page.file.width, page.file.height)
                sourceSize.height: page.limit(page.file.height, page.file.width)
                fillMode: Image.PreserveAspectFit
                autoTransform: true
                asynchronous: true
                smooth: true
            }
        }
    }

    Rectangle {
        width: parent.width
        height: nameLabel.height + 2 * Theme.paddingLarge
        color: Qt.rgba(0, 0, 0, 0.6)
        visible: page.showName && nameLabel.text.length > 0

        Label {
            id: nameLabel

            x: Theme.horizontalPageMargin
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width - 2 * Theme.horizontalPageMargin
            text: page.file.name || ""
            textFormat: Text.PlainText
            truncationMode: TruncationMode.Fade
            color: "white"
        }
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: original.status === Image.Loading && preview.status !== Image.Ready
    }

    ViewPlaceholder {
        enabled: page.failed
        text: qsTr("Could not load the picture")
    }
}
