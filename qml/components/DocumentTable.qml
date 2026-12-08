// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    DocumentTable - a table of texts, as wide as it needs to be; put it in a
    Flickable.

    Properties:
        rows (var)          - a list of rows, each a list of StyledText cells;
                              the first row is the header.
        maxCellWidth (real) - wider texts wrap.

    Signals:
        linkActivated(string link)

    Example:
        DocumentTable {
            rows: [["Name", "Age"], ["Kari", "42"]]
            maxCellWidth: 300
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Grid {
    id: root

    property var rows: []
    property real maxCellWidth: Theme.itemSizeHuge * 2

    readonly property int columnCount: rows.length > 0 ? rows[0].length : 0

    signal linkActivated(string link)

    columns: Math.max(1, columnCount)
    columnSpacing: Theme.paddingLarge
    rowSpacing: Theme.paddingMedium

    Repeater {
        model: root.rows.length * root.columnCount

        Label {
            id: cell

            readonly property int row: Math.floor(index / root.columnCount)

            // Not 0 when empty: the Grid would leave the cell out.
            width: Math.min(Math.ceil(unwrapped.implicitWidth) + 1, root.maxCellWidth)
            text: root.rows[row][index % root.columnCount]
            textFormat: Text.StyledText
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontSizeExtraSmall
            font.bold: row === 0
            linkColor: Theme.highlightColor
            color: row === 0 ? Theme.highlightColor : Theme.primaryColor
            onLinkActivated: root.linkActivated(link)

            // A text that wraps does not always tell its full width.
            Label {
                id: unwrapped

                text: cell.text
                textFormat: Text.StyledText
                font: cell.font
                visible: false
            }
        }
    }
}
