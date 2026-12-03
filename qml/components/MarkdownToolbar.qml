// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    MarkdownToolbar - a row of formatting buttons for a Silica TextArea or
    TextField: bold, italic, strikethrough, code, link, quote and list.
    Inline styles wrap the selection (or put the markers around the cursor),
    quote and list start the current line. Scrolls sideways when the row
    does not fit.

    Properties:
        editor (Item) - the TextArea or TextField to format.

    Example:
        TextArea { id: message }
        MarkdownToolbar { width: parent.width; editor: message }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Flickable {
    id: root

    property Item editor

    readonly property var actions: [
        { label: "B", bold: true, before: "**", after: "**" },
        { label: "I", italic: true, before: "_", after: "_" },
        { label: "S", strike: true, before: "~~", after: "~~" },
        { label: "</>", before: "`", after: "`" },
        { label: "[ ]", before: "[", after: "](https://)" },
        { label: "❝", line: "> " },
        { label: "•", line: "- " }
    ]

    function selection() {
        var start = editor.selectionStart !== undefined ? editor.selectionStart : editor.cursorPosition
        var end = editor.selectionEnd !== undefined ? editor.selectionEnd : editor.cursorPosition
        return { start: Math.min(start, end), end: Math.max(start, end) }
    }

    function wrap(before, after) {
        var range = selection()
        var text = editor.text
        editor.text = text.slice(0, range.start) + before + text.slice(range.start, range.end)
                      + after + text.slice(range.end)
        editor.cursorPosition = range.end + before.length + (range.start === range.end ? 0 : after.length)
    }

    function startLine(marker) {
        var position = editor.cursorPosition
        var text = editor.text
        var lineStart = text.lastIndexOf("\n", position - 1) + 1
        editor.text = text.slice(0, lineStart) + marker + text.slice(lineStart)
        editor.cursorPosition = position + marker.length
    }

    function apply(action) {
        if (action.line)
            startLine(action.line)
        else
            wrap(action.before, action.after)
        editor.forceActiveFocus()
    }

    height: row.height
    contentWidth: row.width
    flickableDirection: Flickable.HorizontalFlick
    clip: contentWidth > width

    Row {
        id: row

        Repeater {
            model: root.actions

            BackgroundItem {
                width: Theme.itemSizeSmall * Math.min(FontScale.factor, 1.4)
                height: width
                enabled: root.editor !== null
                onClicked: root.apply(modelData)

                Label {
                    anchors.centerIn: parent
                    text: modelData.label
                    font.bold: modelData.bold === true
                    font.italic: modelData.italic === true
                    font.strikeout: modelData.strike === true
                    color: parent.highlighted ? Theme.highlightColor : Theme.primaryColor
                }
            }
        }
    }
}
