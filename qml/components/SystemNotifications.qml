// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    SystemNotifications - the app's notifications in Sailfish OS, each with a
    key. Tapping one calls a method of the app over D-Bus, which also starts
    the app when it is closed. Those left from an earlier run are removed at
    start. Invisible.

    Properties:
        service, path, iface, method (string) - the D-Bus method to call.

    Functions:
        publish(var notification, bool quiet) - shows the notification, or
            changes the one with the same key: { key, summary, body, count,
            time (date), arguments (strings for the method) }. quiet: without
            a banner, for one that is there already.
        withdraw(string key) - removes it.

    Signals:
        dismissed(string key) - the user removed or tapped it.

    Example:
        SystemNotifications {
            id: system
            service: "org.example.app"; path: "/"
            iface: "org.example.app"; method: "open"
        }
        system.publish({ key: "a", summary: "kari", body: "Hi", count: 1,
                         time: new Date(), arguments: ["a"] }, false)
*/
import QtQuick 2.0
import Nemo.Notifications 1.0

Item {
    id: root

    property string service
    property string path
    property string iface
    property string method
    property var shown: ({}) // key -> Notification

    signal dismissed(string key)

    function publish(notification, quiet) {
        var item = shown[notification.key]
        if (!item) {
            item = template.createObject(root, { key: notification.key })
            shown[notification.key] = item
        }
        item.summary = notification.summary
        item.body = notification.body
        item.previewSummary = quiet ? "" : notification.summary
        item.previewBody = quiet ? "" : notification.body
        item.itemCount = notification.count
        item.timestamp = notification.time
        item.remoteActions = [tapAction(notification.arguments)]
        item.publish()
    }

    function withdraw(key) {
        var item = take(key)
        if (item)
            item.close()
    }

    function take(key) {
        var item = shown[key]
        delete shown[key]
        if (item)
            item.destroy()
        return item
    }

    function tapAction(methodArguments) {
        return { "name": "default", "displayName": qsTr("Open"), "service": service,
                 "path": path, "iface": iface, "method": method,
                 "arguments": methodArguments }
    }

    function removeOld() {
        var old = finder.notifications()
        for (var i = 0; i < old.length; ++i)
            old[i].close()
    }

    Component.onCompleted: removeOld()

    Notification {
        id: finder
    }

    Component {
        id: template

        Notification {
            property string key

            appName: "FjordTalk"
            appIcon: "/usr/share/icons/hicolor/172x172/apps/harbour-fjordtalk.png"
            category: "x-nemo.messaging.im" // the sound and light of a chat message
            onClosed: {
                if (root.take(key))
                    root.dismissed(key)
            }
        }
    }
}
