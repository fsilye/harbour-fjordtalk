// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// A diagnostic from Settings → App lock: what this phone lets FjordTalk
// use for fingerprint unlocking. SecretsProbe (Sailfish Secrets, allowed
// for Jolla Store apps) and DeviceLockProbe (the device lock's own API,
// not allowed there) are each loaded with a Loader, so a module that is
// missing or refused only shows as an error line. The report can be
// copied and sent to the developer.
import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    property var lines: []

    function add(line) {
        var copy = lines.slice()
        copy.push(line)
        lines = copy
    }

    function loaderState(name, loader) {
        if (loader.status === Loader.Error)
            add(name + ": could not be loaded (missing or refused)")
        if (loader.status !== Loader.Ready)
            return
        loader.item.report.connect(page.add)
        loader.item.start()
    }

    objectName: "fingerprintCheckPage"
    allowedOrientations: Orientation.All

    Loader {
        id: secretsLoader

        source: "SecretsProbe.qml"
        onStatusChanged: page.loaderState("Sailfish.Secrets", secretsLoader)
    }

    Loader {
        id: deviceLockLoader

        source: "DeviceLockProbe.qml"
        onStatusChanged: page.loaderState("org.nemomobile.devicelock", deviceLockLoader)
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        PullDownMenu {
            MenuItem {
                text: qsTr("Copy report")
                onClicked: Clipboard.text = page.lines.join("\n")
            }

            MenuItem {
                text: qsTr("Try a system prompt")
                enabled: !!secretsLoader.item
                onClicked: secretsLoader.item.tryPrompt()
            }
        }

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingSmall

            PageHeader {
                title: qsTr("Fingerprint check")
            }

            ParagraphLabel {
                text: qsTr("What this phone lets FjordTalk use. \"Try a system prompt\" in the pulley menu asks Sailfish OS to protect a test value with its own dialog: note what the dialog asks for (fingerprint, lock code or a new passphrase), then copy the report.")
                color: Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeSmall
            }

            Repeater {
                model: page.lines

                Label {
                    x: Theme.horizontalPageMargin
                    width: column.width - 2 * x
                    wrapMode: Text.WrapAnywhere
                    font.pixelSize: Theme.fontSizeExtraSmall
                    text: modelData
                }
            }
        }

        VerticalScrollDecorator {}
    }
}
