// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The user's files in Nextcloud (nextcloudFiles), to choose one to share in
// a chat. Tapping a folder opens it, the first row leads back up, and a file
// leads to NextcloudSharePage; the pulley menu shares the open folder. The
// page opens in the folder used last. linkCreated() hands over the link.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    readonly property bool atTop: nextcloudFiles.path === "/"
    readonly property string folderName: nextcloudFiles.path.split("/").pop()

    signal linkCreated(string url, string name)

    function share(path, name, kind) {
        var sharePage = pageStack.push(Qt.resolvedUrl("NextcloudSharePage.qml"),
                                       { path: path, name: name, kind: kind })
        sharePage.linkCreated.connect(page.linkCreated)
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: nextcloudFiles.reload()

    SilicaListView {
        id: listView

        anchors.fill: parent
        model: nextcloudFiles

        PullDownMenu {
            busy: nextcloudFiles.busy

            MenuItem {
                text: qsTr("Refresh")
                onClicked: nextcloudFiles.reload()
            }

            MenuItem {
                text: qsTr("Share this folder")
                visible: nextcloudFiles.shareable
                onClicked: page.share(nextcloudFiles.path, page.folderName, "folder")
            }
        }

        header: Column {
            width: listView.width

            PageHeader {
                title: page.atTop ? qsTr("Nextcloud") : page.folderName
                description: page.atTop ? qsTr("Choose a file to share") : nextcloudFiles.path
            }

            ErrorLabel {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: nextcloud.errorText || nextcloudFiles.errorText
            }

            BackgroundItem {
                width: parent.width
                visible: !page.atTop
                onClicked: nextcloudFiles.openParent()

                Label {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("Up one folder")
                    truncationMode: TruncationMode.Fade
                    color: Theme.highlightColor
                }
            }
        }

        delegate: FileDelegate {
            name: model.name
            kind: model.kind
            detail: model.folder ? "" : Format.formatFileSize(model.size)
            createdAt: model.modifiedAt
            enabled: model.folder || model.shareable
            opacity: enabled ? 1.0 : Theme.opacityLow
            onClicked: {
                if (model.folder)
                    nextcloudFiles.open(model.path)
                else
                    page.share(model.path, model.name, model.kind)
            }
        }

        ViewPlaceholder {
            enabled: listView.count === 0 && !nextcloudFiles.busy
                     && nextcloudFiles.errorText.length === 0 && nextcloud.loggedIn
            text: qsTr("The folder is empty")
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: nextcloudFiles.busy
    }
}
