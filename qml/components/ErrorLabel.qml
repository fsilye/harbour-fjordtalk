// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    ErrorLabel - a wrapped, centred message in the error colour that hides
    itself while it has no text.

    Properties:
        text (string) - the message; an empty string hides the label.

    Example:
        ErrorLabel {
            x: Theme.horizontalPageMargin
            width: parent.width - 2 * Theme.horizontalPageMargin
            text: backend.errorText
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Label {
    horizontalAlignment: Text.AlignHCenter
    wrapMode: Text.Wrap
    color: Theme.errorColor
    font.pixelSize: Theme.fontSizeSmall
    visible: text.length > 0
}
