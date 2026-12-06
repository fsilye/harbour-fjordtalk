// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    PlaceSetter - one place for the location-based custom status (the
    office or home): its emoji and name, the pinned coordinates (or "Not
    set"), and buttons to pin it at the current position, to pick it in a
    map app, and to clear it. It only asks (signals); the owner does it.

    Properties:
        title (string)         - e.g. "Work place".
        iconSource (url)       - the emoji picture.
        placeText (string)     - "59.91270, 10.74610", or empty when not set.
        locating (bool)        - a position is being found (disables Here).
        mapsAvailable (bool)   - show the map button.

    Signals: hereRequested(), mapsRequested(), clearRequested().

    Example:
        PlaceSetter {
            width: parent.width
            title: qsTr("Work place")
            placeText: geoFence.officeText
            onHereRequested: geoFence.useCurrentPosition("office")
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Column {
    id: root

    property string title
    property url iconSource
    property string placeText
    property bool locating
    property bool mapsAvailable

    signal hereRequested()
    signal mapsRequested()
    signal clearRequested()

    spacing: Theme.paddingSmall

    Row {
        x: Theme.horizontalPageMargin
        width: parent.width - 2 * Theme.horizontalPageMargin
        spacing: Theme.paddingMedium

        Image {
            width: Theme.iconSizeSmallPlus
            height: width
            anchors.verticalCenter: parent.verticalCenter
            sourceSize.width: width
            sourceSize.height: height
            source: root.iconSource
        }

        Column {
            width: parent.width - Theme.iconSizeSmallPlus - parent.spacing
            anchors.verticalCenter: parent.verticalCenter

            Label {
                width: parent.width
                text: root.title
                truncationMode: TruncationMode.Fade
                color: Theme.highlightColor
            }

            Label {
                width: parent.width
                text: root.placeText.length > 0 ? root.placeText : qsTr("Not set")
                truncationMode: TruncationMode.Fade
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryColor
            }
        }
    }

    Flow {
        x: Theme.horizontalPageMargin
        width: parent.width - 2 * Theme.horizontalPageMargin
        spacing: Theme.paddingMedium

        Button {
            text: qsTr("I am here")
            enabled: !root.locating
            onClicked: root.hereRequested()
        }

        Button {
            text: qsTr("Organic Maps")
            visible: root.mapsAvailable
            onClicked: root.mapsRequested()
        }

        Button {
            text: qsTr("Clear")
            visible: root.placeText.length > 0
            onClicked: root.clearRequested()
        }
    }
}
