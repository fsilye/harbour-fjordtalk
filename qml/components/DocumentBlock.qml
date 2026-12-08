// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    DocumentBlock - one part of a Markdown document: a heading, paragraph, list
    item, quote, code, table or line. Code and tables that are wider than the
    screen scroll sideways.

    Properties:
        block (var) - { type, level, text, marker, rows }, as MarkdownBlock
                      gives them.

    Signals:
        linkActivated(string link)

    Example:
        DocumentBlock {
            width: parent.width
            block: { "type": "heading", "level": 1, "text": "Hello" }
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Item {
    id: root

    property var block: ({})

    readonly property bool heading: block.type === "heading"
    readonly property bool item: block.type === "item"
    readonly property bool quote: block.type === "quote"
    readonly property bool scrolling: block.type === "code" || block.type === "table"
    readonly property bool rule: block.type === "rule"
    readonly property real step: Theme.paddingLarge * 1.5
    // Paragraphs inside a list item stand below its text.
    readonly property real indent: heading || scrolling || rule ? 0 : block.level * step
    readonly property var headingSizes: [Theme.fontSizeExtraLarge, Theme.fontSizeLarge,
                                         Theme.fontSizeMedium]

    signal linkActivated(string link)

    function textSize() {
        return heading ? headingSizes[Math.min(block.level, 3) - 1] : Theme.fontSizeSmall
    }

    height: (scrolling ? wide.height : rule ? 1 : label.height)
            + (item ? Theme.paddingSmall : Theme.paddingLarge)

    Rectangle {
        x: Theme.horizontalPageMargin
        width: parent.width - 2 * x
        height: 1
        color: Theme.rgba(Theme.primaryColor, 0.3)
        visible: root.rule
    }

    // The line beside a quote.
    Rectangle {
        x: label.x - Theme.paddingMedium
        width: Theme.paddingSmall / 2
        height: label.height
        color: Theme.highlightColor
        visible: root.quote
    }

    Label {
        id: markerLabel

        x: Theme.horizontalPageMargin + root.indent
        text: root.item ? root.block.marker : ""
        textFormat: Text.PlainText
        font.pixelSize: label.font.pixelSize
        color: Theme.highlightColor
        visible: root.item
    }

    Label {
        id: label

        x: Theme.horizontalPageMargin + root.indent
           + (root.item ? Math.max(root.step, markerLabel.width + Theme.paddingSmall) : 0)
        width: root.width - x - Theme.horizontalPageMargin
        text: root.scrolling || root.rule ? "" : root.block.text
        textFormat: Text.StyledText
        wrapMode: Text.Wrap
        font.pixelSize: root.textSize()
        font.bold: root.heading
        font.italic: root.quote
        linkColor: Theme.highlightColor
        color: root.heading ? Theme.highlightColor : Theme.primaryColor
        visible: !root.scrolling && !root.rule
        onLinkActivated: root.linkActivated(link)
    }

    Rectangle {
        id: wide

        x: Theme.horizontalPageMargin
        width: parent.width - 2 * x
        height: flickable.contentHeight
        radius: Theme.paddingSmall
        color: Theme.rgba(Theme.primaryColor, 0.1)
        visible: root.scrolling

        Flickable {
            id: flickable

            anchors.fill: parent
            contentWidth: content.width + 2 * Theme.paddingMedium
            contentHeight: content.height + 2 * Theme.paddingMedium
            flickableDirection: Flickable.HorizontalFlick
            interactive: contentWidth > width
            clip: true

            Loader {
                id: content

                x: Theme.paddingMedium
                y: Theme.paddingMedium
                sourceComponent: root.block.type === "code" ? codeText
                                 : root.block.type === "table" ? table : null
            }
        }
    }

    Component {
        id: codeText

        Label {
            text: root.block.text
            textFormat: Text.PlainText
            font.family: "monospace"
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.primaryColor
        }
    }

    Component {
        id: table

        DocumentTable {
            rows: root.block.rows
            maxCellWidth: root.width * 0.6
            onLinkActivated: root.linkActivated(link)
        }
    }
}
