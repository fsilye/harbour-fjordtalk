// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The Calls stop point (0.48, docs/CALLS-PLAN.md): joins the chat's call
// with sound only, to find out whether way A holds - livekit-client in a
// web view the user does not see (calls/call.html), with a Silica page on
// top. It shows how the call goes, measures CPU, memory and battery
// (CallMeter), notes when FjordTalk goes to the background, and makes a
// report to copy or save in Documents. The report holds no names, ids or
// tokens: only states, times and numbers, and what the user chose below.
//
// The microphone starts off, as in Mattermost. The web view's microphone
// request is answered here without a dialog (PopupProvider), for the
// microphone only and only for FjordTalk's own page.
import QtQuick 2.0
import Sailfish.Silica 1.0
import Sailfish.WebView 1.0
import Sailfish.WebView.Popups 1.0
import FjordTalk 1.0
import "../components"

WebViewPage {
    id: page

    property string channelId
    property string channelName

    property string url
    property string token
    property bool joinSent
    property string sessionError
    property var callState: ({})
    property var appEvents: [] // [seconds since start, text]
    property real openedAt: Date.now()
    // How the web page itself is doing, for when call.js never answers:
    // the page's file ("cache" or "installed"), how many states came
    // through its title, and what the page said before call.js ran.
    property string pageFile
    property int updates
    property int commands
    property int seconds1
    property var probe: null // { probe: readyState, lk: typeof LivekitClient, errors: [] }
    property string probeText

    readonly property string phase: sessionError.length > 0 ? "failed"
                                    : callState.phase || (probe ? "noscript"
                                                          : url.length > 0 ? "loading" : "session")
    readonly property bool inCall: phase === "connected" || phase === "reconnecting"
    readonly property bool microphoneOn: callState.microphone === "on"
                                         || callState.microphone === "starting"

    function phaseText(value) {
        switch (value) {
        case "session": return qsTr("Asking the server")
        case "loading": return qsTr("Starting the sound")
        case "ready": return qsTr("Starting the sound")
        case "noscript": return qsTr("The sound page did not start")
        case "connecting": return qsTr("Connecting")
        case "connected": return qsTr("In the call")
        case "reconnecting": return qsTr("Connecting again")
        case "left": return qsTr("Left the call")
        case "dropped": return qsTr("The connection was lost")
        case "failed": return qsTr("Failed")
        }
        return value
    }

    function seconds(ms) {
        return ms === undefined || ms < 0 ? "–" : (ms / 1000).toFixed(1) + " s"
    }

    function percent(value) {
        return value.toFixed(0) + " %"
    }

    function battery(value) {
        return value < 0 ? "?" : value + " %"
    }

    function minutes(s) {
        var m = Math.floor(s / 60)
        var r = s % 60
        return m + ":" + (r < 10 ? "0" : "") + r
    }

    function noteApp(text) {
        var list = appEvents.slice()
        list.push([Math.round((Date.now() - openedAt) / 1000), text])
        appEvents = list
    }

    function noteProbe(value) {
        var errors = value.errors || []
        var text = "page " + value.probe + ", livekit-client " + value.lk
                + (errors.length > 0 ? ", errors: " + errors.join("; ") : "")
        if (text !== probeText) {
            probeText = text
            noteApp(text)
        }
    }

    // The page's title carries its state (see calls/call.js, publish()).
    function readTitle(title) {
        title = String(title || "")
        var space = title.indexOf(" ")
        var kind = title.substring(0, space)
        if (kind !== "fjordtalk" && kind !== "fjordtalk-probe")
            return
        var value
        try {
            value = JSON.parse(title.substring(space + 1))
        } catch (e) {
            noteApp("state not understood")
            return
        }
        updates += 1
        if (kind === "fjordtalk-probe") {
            probe = value
            noteProbe(value)
        } else {
            callState = value
            tryJoin()
        }
    }

    function tryJoin() {
        if (joinSent || url.length === 0 || callState.phase !== "ready")
            return
        joinSent = true
        meter.running = true
        command("join", [url, token])
    }

    // A command for call.js through the page's data-fjordtalk attribute.
    function command(name, args) {
        commands += 1
        var text = JSON.stringify({ n: commands, name: name, args: args || [] })
        var script = "document.documentElement.setAttribute('data-fjordtalk', "
                + JSON.stringify(text) + ")"
        var failed = function(error) {
            page.noteApp(name + " not sent: " + String(error).slice(0, 120))
        }
        try {
            web.runJavaScript(script, undefined, failed)
        } catch (e) {
            web.runJavaScript(script)
        }
    }

    function poll() {
        seconds1 += 1
        if (seconds1 === 10 && updates === 0)
            noteApp("no state from the page")
        tryJoin()
    }

    function setMuted(muted) {
        command("setMuted", [muted])
    }

    function leave() {
        if (updates > 0)
            command("leave")
        meter.running = false
    }

    // The microphone, for FjordTalk's own page only.
    function answerDevices(request) {
        var devices = request.devices || {}
        var origin = String(request.origin || "")
        if (!("microphone" in devices) || (origin.length > 0 && origin.indexOf("file") !== 0
                                           && origin !== "null")) {
            noteApp("device request refused")
            request.rejected()
            return
        }
        request.choices = { microphone: 0 }
        noteApp("microphone allowed")
        request.accepted()
    }

    function report() {
        var s = callState
        var lines = [
            "FjordTalk " + appVersion + " - Calls test (0.48)",
            "Calls " + calls.version + " (" + calls.transport + ")",
            "Date: " + Qt.formatDateTime(new Date(page.openedAt), "yyyy-MM-dd hh:mm"),
            "",
            "Sound page: " + page.pageFile + ", states " + page.updates + ", commands " + page.commands
                + (page.probeText ? ", " + page.probeText : ""),
            "State: " + page.phase + (s.error ? " (" + s.error + ")" : "")
                + (page.sessionError ? " (" + page.sessionError + ")" : ""),
            "Browser supported by livekit-client: " + (s.supported ? "yes" : "no"),
            "Connected after: " + seconds(s.connectMs),
            "First sound after: " + seconds(s.firstAudioMs),
            "Microphone: " + (s.microphone || "-") + (s.microphoneError ? " (" + s.microphoneError + ")" : ""),
            "Others in the call: " + (s.others || 0),
            "Reconnects: " + (s.reconnects || 0),
            "Sound held back by Gecko: " + (s.canPlayAudio === false ? "yes" : "no"),
            "",
            "Measured for: " + minutes(meter.seconds),
            "App CPU (one core): now " + percent(meter.appCpu) + ", average " + percent(meter.appCpuAverage),
            "Phone CPU (all cores): now " + percent(meter.phoneCpu) + ", average " + percent(meter.phoneCpuAverage),
            "Memory: " + meter.memoryMb + " MB, peak " + meter.memoryPeakMb + " MB",
            "Battery: " + battery(meter.batteryStart) + " -> " + battery(meter.batteryNow),
            "",
            "Sound came from: " + soundFrom.value,
            "Echo: " + echo.value,
            "Sound quality: " + quality.value,
            "",
            "Events (seconds since joining):"
        ]
        var events = s.events || []
        for (var i = 0; i < events.length; i++)
            lines.push("  " + (events[i][0] / 1000).toFixed(1) + "  " + events[i][1])
        lines.push("", "App (seconds since the page opened):")
        for (var j = 0; j < appEvents.length; j++)
            lines.push("  " + appEvents[j][0] + "  " + appEvents[j][1])
        return lines.join("\n") + "\n"
    }

    allowedOrientations: Orientation.All
    Component.onCompleted: {
        var made = calls.pageUrl().toString()
        pageFile = made.length > 0 ? "cache" : "installed"
        web.url = made.length > 0 ? made : Qt.resolvedUrl("../../calls/call.html")
        noteApp("sound page from " + pageFile)
        calls.requestSession(channelId)
    }
    // Nothing is opened from this page: going away is leaving it.
    onStatusChanged: {
        if (status === PageStatus.Deactivating)
            leave()
    }
    Component.onDestruction: meter.running = false

    Connections {
        target: calls
        onSessionReady: {
            if (channelId !== page.channelId)
                return
            page.url = url
            page.token = token
            page.noteApp("session from the server")
        }
        onSessionFailed: {
            if (channelId !== page.channelId)
                return
            page.sessionError = errorText
            page.noteApp("no session: " + errorText)
        }
    }

    // Screen off, another app in front: does the sound go on?
    Connections {
        target: Qt.application
        onStateChanged: page.noteApp(Qt.application.state === Qt.ApplicationActive
                                     ? "FjordTalk in front" : "FjordTalk in the background")
    }

    CallMeter {
        id: meter
    }

    Timer {
        interval: 1000
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: page.poll()
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        PullDownMenu {
            MenuItem {
                text: qsTr("Save the report in Documents")
                onClicked: {
                    var path = meter.save(page.report())
                    page.noteApp(path.length > 0 ? "report saved" : "report not saved")
                    savedLabel.text = path.length > 0 ? qsTr("Saved: %1").arg(path)
                                                      : qsTr("The report could not be saved.")
                }
            }
            MenuItem {
                text: qsTr("Copy the report")
                onClicked: Clipboard.text = page.report()
            }
        }

        Column {
            id: column

            width: parent.width
            spacing: Theme.paddingSmall

            PageHeader {
                title: qsTr("Calls test")
                description: page.channelName
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryHighlightColor
                text: qsTr("Joins this chat's call with sound only, to test the sound and measure "
                           + "CPU and battery. Talk with someone on a computer for 10 minutes, "
                           + "try the loudspeaker and turn the screen off for a while. Then save "
                           + "the report from the pull-down menu.")
            }

            Label {
                id: savedLabel

                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.highlightColor
                visible: text.length > 0
            }

            SectionHeader { text: qsTr("The call") }

            DetailItem {
                label: qsTr("State")
                value: page.phaseText(page.phase)
            }
            DetailItem {
                label: qsTr("Problem")
                value: page.sessionError || page.callState.error || page.callState.microphoneError || ""
                visible: value.length > 0
            }
            DetailItem {
                label: qsTr("Connected after")
                value: page.seconds(page.callState.connectMs)
            }
            DetailItem {
                label: qsTr("First sound after")
                value: page.seconds(page.callState.firstAudioMs)
            }
            DetailItem {
                label: qsTr("Others in the call")
                value: page.callState.others !== undefined ? page.callState.others : "–"
            }
            DetailItem {
                label: qsTr("Speaking now")
                value: page.callState.speaking !== undefined ? page.callState.speaking : "–"
            }
            DetailItem {
                label: qsTr("Reconnects")
                value: page.callState.reconnects !== undefined ? page.callState.reconnects : "–"
            }

            Flow {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                spacing: Theme.paddingMedium

                Button {
                    text: page.microphoneOn ? qsTr("Microphone off") : qsTr("Microphone on")
                    enabled: page.inCall
                    onClicked: page.setMuted(page.microphoneOn)
                }
                Button {
                    text: qsTr("Start the sound")
                    visible: page.callState.canPlayAudio === false
                    onClicked: page.command("startAudio")
                }
                Button {
                    text: qsTr("Leave")
                    enabled: page.inCall || page.phase === "connecting"
                    onClicked: page.leave()
                }
            }

            SectionHeader { text: qsTr("Measurements") }

            DetailItem {
                label: qsTr("Time")
                value: page.minutes(meter.seconds)
            }
            DetailItem {
                label: qsTr("FjordTalk's CPU")
                value: page.percent(meter.appCpu) + " · " + qsTr("average %1").arg(page.percent(meter.appCpuAverage))
            }
            DetailItem {
                label: qsTr("Phone's CPU")
                value: page.percent(meter.phoneCpu) + " · " + qsTr("average %1").arg(page.percent(meter.phoneCpuAverage))
            }
            DetailItem {
                label: qsTr("Memory")
                value: meter.memoryMb + " MB · " + qsTr("peak %1 MB").arg(meter.memoryPeakMb)
            }
            DetailItem {
                label: qsTr("Battery")
                value: page.battery(meter.batteryStart) + " → " + page.battery(meter.batteryNow)
            }

            SectionHeader { text: qsTr("What you heard") }

            ComboBox {
                id: soundFrom

                label: qsTr("Sound came from")
                menu: ContextMenu {
                    MenuItem { text: qsTr("Not noted") }
                    MenuItem { text: qsTr("Loudspeaker") }
                    MenuItem { text: qsTr("Earpiece") }
                    MenuItem { text: qsTr("Headset") }
                    MenuItem { text: qsTr("No sound") }
                }
            }
            ComboBox {
                id: echo

                label: qsTr("Echo for the others")
                menu: ContextMenu {
                    MenuItem { text: qsTr("Not noted") }
                    MenuItem { text: qsTr("None") }
                    MenuItem { text: qsTr("A little") }
                    MenuItem { text: qsTr("A lot") }
                }
            }
            ComboBox {
                id: quality

                label: qsTr("Sound quality")
                menu: ContextMenu {
                    MenuItem { text: qsTr("Not noted") }
                    MenuItem { text: qsTr("Good") }
                    MenuItem { text: qsTr("Fair") }
                    MenuItem { text: qsTr("Poor") }
                }
            }

            SectionHeader { text: qsTr("Events") }

            Repeater {
                model: page.callState.events || []

                Label {
                    x: Theme.horizontalPageMargin
                    width: column.width - 2 * x
                    wrapMode: Text.Wrap
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: Theme.secondaryColor
                    text: (modelData[0] / 1000).toFixed(1) + " s  " + modelData[1]
                }
            }
        }
    }

    // The sound runs here; the page has no looks of its own.
    WebView {
        id: web

        anchors.bottom: parent.bottom
        width: Theme.paddingMedium
        height: width
        onLoadingChanged: page.noteApp(loading ? "page loading" : "page loaded")
        onTitleChanged: page.readTitle(title)
        popupProvider: PopupProvider {
            webrtcPermissionPopup: devicesRequest
        }
    }

    // Answers the web view's microphone request without a dialog.
    Component {
        id: devicesRequest

        Item {
            id: request

            // As Sailfish.WebView's WebrtcPermissionInterface.
            property string origin
            property var devices
            property bool rememberValue: false
            property var choices: ({})
            signal accepted()
            signal rejected()

            visible: false

            // After PopupOpener has connected to accepted and rejected.
            Timer {
                interval: 0
                running: true
                onTriggered: page.answerDevices(request)
            }
        }
    }
}
