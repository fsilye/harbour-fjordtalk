// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    CallNotification - a ringing call's notification in Sailfish OS (0.50),
    with Answer and Decline. Tapping it, or a button, calls a method of the
    app over D-Bus with the chat's id: showMethod, answerMethod or
    declineMethod. The sound comes from elsewhere (Ringer). Invisible.

    Properties:
        service, path, iface (string) - where the methods are.
        showMethod, answerMethod, declineMethod (string) - the methods.

    Functions:
        show(string channelId, string summary, string body)
        close()

    Example:
        CallNotification {
            id: ringing
            service: "org.example.app"; path: "/"; iface: "org.example.app"
            showMethod: "showCall"; answerMethod: "answerCall"
            declineMethod: "declineCall"
        }
        ringing.show(channelId, "kari", "is calling you")
*/
import QtQuick 2.0
import Nemo.Notifications 1.0

Item {
    id: root

    property string service
    property string path
    property string iface
    property string showMethod
    property string answerMethod
    property string declineMethod

    function action(name, displayName, method, channelId) {
        return { "name": name, "displayName": displayName, "service": service, "path": path,
                 "iface": iface, "method": method, "arguments": [channelId] }
    }

    function show(channelId, summary, body) {
        notification.summary = summary
        notification.body = body
        notification.previewSummary = summary
        notification.previewBody = body
        notification.timestamp = new Date()
        notification.remoteActions = [
            action("default", qsTr("Show"), showMethod, channelId),
            action("decline", qsTr("Decline"), declineMethod, channelId),
            action("answer", qsTr("Answer"), answerMethod, channelId)
        ]
        notification.publish()
    }

    function close() {
        notification.close()
    }

    Notification {
        id: notification

        appName: "FjordTalk"
        appIcon: "/usr/share/icons/hicolor/172x172/apps/harbour-fjordtalk.png"
        urgency: Notification.Critical
    }
}
