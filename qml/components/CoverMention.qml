// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    CoverMention - one page of the cover: the latest message of a
    LatestMention ("latestMention" or "latestAllMention"): a title, who
    wrote it and when, in which chat, and the first words. Fills its parent
    above the cover action area.

    Properties:
        title (string)      - what the page is, e.g. "Mentions you".
        emptyText (string)  - shown while there is no message.
        mention (var)       - the LatestMention to show.

    Example:
        CoverMention { title: qsTr("Mentions you"); emptyText: qsTr("No mentions")
                       mention: latestMention }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Item {
    id: root

    property string title
    property string emptyText
    property var mention

    anchors {
        fill: parent
        topMargin: 2 * Theme.paddingLarge
        leftMargin: Theme.paddingLarge
        rightMargin: Theme.paddingLarge
        bottomMargin: Theme.itemSizeSmall
    }

    Column {
        width: parent.width
        spacing: Theme.paddingSmall

        Label {
            width: parent.width
            text: root.title
            truncationMode: TruncationMode.Fade
            color: Theme.highlightColor
            font.pixelSize: Theme.fontSizeSmall
        }

        Label {
            width: parent.width
            text: root.mention.found
                  ? root.mention.author + " · "
                    + Format.formatDate(root.mention.createdAt, Formatter.DurationElapsedShort)
                  : root.emptyText
            truncationMode: TruncationMode.Fade
            color: Theme.primaryColor
            font.pixelSize: Theme.fontSizeExtraSmall
        }

        Label {
            width: parent.width
            text: root.mention.channelName
            truncationMode: TruncationMode.Fade
            color: Theme.secondaryHighlightColor
            font.pixelSize: Theme.fontSizeExtraSmall
            visible: root.mention.found
        }

        Label {
            width: parent.width
            text: root.mention.snippet
            wrapMode: Text.Wrap
            maximumLineCount: 4
            elide: Text.ElideRight
            color: Theme.secondaryColor
            font.pixelSize: Theme.fontSizeExtraSmall
            visible: root.mention.found
        }
    }
}
