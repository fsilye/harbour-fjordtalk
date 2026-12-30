// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    AttachmentCard - one message attachment from an integration (a poll,
    a bot's report): a bar in its color on the left, then the pretext, the
    author, the title (a link when it has one), the text, the fields (short
    ones two side by side), a picture, the buttons and menus, and the
    footer. As wide as maxWidth.

    Properties:
        attachment (var) - { color, pretext, authorName, title, titleLink,
                           text, footer, imageUrl, fields: [{ title, html,
                           short }], actions: [{ id, name, type ("button" or
                           "select"), style, cookie, options, dataSource,
                           disabled }] }, as PostsModel's
                           "messageAttachments" role gives them.
        maxWidth (real)

    Signals:
        actionClicked(var action) - a button or menu; a menu's option is
                                    picked by the page.
        linkActivated(string link)

    Example:
        AttachmentCard {
            attachment: { "title": "Lunch?", "actions": [{ "id": "a", "name": "Yes" }] }
            maxWidth: parent.width
            onActionClicked: console.log(action.id)
        }
*/
import QtQuick 2.0
import Sailfish.Silica 1.0

Item {
    id: root

    property var attachment: ({})
    property real maxWidth: Theme.itemSizeHuge * 3

    readonly property real barWidth: Theme.paddingSmall / 2
    readonly property real contentWidth: maxWidth - barWidth - Theme.paddingMedium
    readonly property var styleColors: ({
        "primary": Theme.highlightColor, "success": "#00c100", "good": "#00c100",
        "warning": "#dede01", "danger": "#e40303"
    })

    signal actionClicked(var action)
    signal linkActivated(string link)

    function titleText() {
        var title = (attachment.title || "").replace(/&/g, "&amp;").replace(/</g, "&lt;")
        var link = (attachment.titleLink || "").replace(/&/g, "&amp;").replace(/"/g, "&quot;")
                .replace(/</g, "&lt;")
        return link.length > 0 ? "<a href=\"" + link + "\">" + title + "</a>" : title
    }

    width: maxWidth
    height: column.height

    Rectangle {
        width: root.barWidth
        height: parent.height
        radius: width / 2
        color: root.attachment.color ? root.attachment.color : Theme.secondaryColor
    }

    Column {
        id: column

        x: root.barWidth + Theme.paddingMedium
        width: root.contentWidth
        spacing: Theme.paddingSmall

        Label {
            width: parent.width
            text: root.attachment.pretext || ""
            textFormat: Text.StyledText
            wrapMode: Text.Wrap
            linkColor: Theme.highlightColor
            visible: text.length > 0
            onLinkActivated: root.linkActivated(link)
        }

        Label {
            width: parent.width
            text: root.attachment.authorName || ""
            truncationMode: TruncationMode.Fade
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.secondaryColor
            visible: text.length > 0
        }

        Label {
            width: parent.width
            text: root.titleText()
            textFormat: Text.StyledText
            wrapMode: Text.Wrap
            font.bold: true
            linkColor: Theme.highlightColor
            visible: (root.attachment.title || "").length > 0
            onLinkActivated: root.linkActivated(link)
        }

        Label {
            width: parent.width
            text: root.attachment.text || ""
            textFormat: Text.StyledText
            wrapMode: Text.Wrap
            linkColor: Theme.highlightColor
            visible: text.length > 0
            onLinkActivated: root.linkActivated(link)
        }

        Flow {
            width: parent.width
            spacing: Theme.paddingMedium
            visible: (root.attachment.fields || []).length > 0

            Repeater {
                model: root.attachment.fields || []

                Column {
                    width: modelData.short ? (root.contentWidth - Theme.paddingMedium) / 2
                                           : root.contentWidth

                    Label {
                        width: parent.width
                        text: modelData.title
                        wrapMode: Text.Wrap
                        font.pixelSize: Theme.fontSizeSmall
                        font.bold: true
                        visible: text.length > 0
                    }

                    Label {
                        width: parent.width
                        text: modelData.html
                        textFormat: Text.StyledText
                        wrapMode: Text.Wrap
                        font.pixelSize: Theme.fontSizeSmall
                        linkColor: Theme.highlightColor
                        onLinkActivated: root.linkActivated(link)
                    }
                }
            }
        }

        Image {
            width: Math.min(parent.width, implicitWidth)
            height: status === Image.Ready ? width * implicitHeight / Math.max(1, implicitWidth) : 0
            source: root.attachment.imageUrl || ""
            fillMode: Image.PreserveAspectFit
            asynchronous: true
            visible: source.toString().length > 0
        }

        Flow {
            width: parent.width
            spacing: Theme.paddingSmall
            visible: (root.attachment.actions || []).length > 0

            Repeater {
                model: root.attachment.actions || []

                MouseArea {
                    id: button

                    readonly property color tint: root.styleColors[modelData.style] || Theme.primaryColor
                    readonly property bool usable: !modelData.disabled
                            && (modelData.type !== "select" || modelData.options.length > 0)

                    width: Math.min(root.contentWidth,
                                    buttonLabel.implicitWidth + 2 * Theme.paddingMedium)
                    height: Math.max(Theme.itemSizeExtraSmall * 0.8,
                                     buttonLabel.implicitHeight + Theme.paddingMedium)
                    enabled: usable
                    opacity: usable ? 1.0 : Theme.opacityLow
                    onClicked: root.actionClicked(modelData)

                    Rectangle {
                        anchors.fill: parent
                        radius: Theme.paddingSmall
                        color: Theme.rgba(button.tint, button.pressed ? 0.35 : 0.15)
                        border.width: Math.max(1, Theme.paddingSmall / 4)
                        border.color: Theme.rgba(button.tint, 0.6)
                    }

                    Label {
                        id: buttonLabel

                        anchors.centerIn: parent
                        width: Math.min(implicitWidth, root.contentWidth - 2 * Theme.paddingMedium)
                        text: modelData.name + (modelData.type === "select" ? " ▾" : "")
                        truncationMode: TruncationMode.Fade
                        font.pixelSize: Theme.fontSizeSmall
                        color: button.pressed ? Theme.highlightColor : Theme.primaryColor
                    }
                }
            }
        }

        Label {
            width: parent.width
            text: root.attachment.footer || ""
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontSizeTiny
            color: Theme.secondaryColor
            visible: text.length > 0
        }
    }
}
