// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The call the user is in (0.49, docs/CALLS-PLAN.md): it lives in the app
// window, so the call goes on whatever page is shown. It joins with
// calls.requestSession() (POST /plugins/{id}/livekit-token, as Mattermost
// Mobile: no WebSocket message) and runs the sound in a WebView the user
// does not see, with FjordTalk's own page (calls/call.html, written into
// the cache by calls.pageUrl()). The page gives its state through its
// title and takes commands through an attribute (see calls/call.js).
//
// The pages see the call as calls.current and ask for things through
// calls.join(), leave(), setMuted(), startAudio() and makeReport(), which
// end up here. The WebView is only there during a call: Gecko takes about
// half a gigabyte.
//
// Video (0.52): the WebView is one pixel out of sight, and moves to where
// CallPage wants the video (calls.videoArea, scene coordinates) while that
// page shows a screen share or a camera. The user's camera (calls.setCamera,
// switchCamera) is only offered in direct messages when the server has
// EnableVideo.
import QtQuick 2.0
import Sailfish.Silica 1.0
import Sailfish.WebView 1.0
import Sailfish.WebView.Popups 1.0
import Nemo.KeepAlive 1.2
import QtMultimedia 5.0
import FjordTalk 1.0

Item {
    id: engine

    property string channelId
    property string channelName
    property string channelType

    // The WebView is loaded while this is true.
    property bool wanted
    property string url
    property string token
    property string sessionId // the user's own, from livekit-token
    property var captions: [] // [{ n, user, text, at }], the last 5 s (live captions)
    property int captionCount
    property bool wasRecording
    property string sessionError
    property var pageState: ({})
    property bool joinSent
    property int commands
    property int states
    property real openedAt
    property real connectedAt
    property int seconds
    property string endText
    property string notice
    property var appEvents: [] // [seconds since joining, text], for the report
    // The user started the call (there was none in the chat): in a direct
    // message, the ring-back tone plays until the other one joins, for 30
    // seconds at most, when the server rings (0.50, as Mattermost Mobile).
    property bool started
    readonly property bool ringingBack: started && channelType === "D" && calls.ringing
                                        && inCall && seconds < 30
                                        && (pageState.people || []).length <= 1

    readonly property var web: webLoader.item
    readonly property string phase: sessionError.length > 0 ? "failed"
                                    : !wanted ? (endText.length > 0 ? "over" : "")
                                    : pageState.phase || "starting"
    readonly property bool active: wanted && phase !== "failed" && phase !== "ended"
                                   && phase !== "removed" && phase !== "dropped"
                                   && phase !== "left"
    readonly property bool inCall: phase === "connected" || phase === "reconnecting"
    readonly property bool canCamera: calls.videoEnabled && channelType === "D"
    // calls.videoArea in this item's coordinates (the window may be turned).
    readonly property rect videoRect: {
        var r = calls.videoArea
        if (!inCall || r.width <= 1 || r.height <= 1)
            return Qt.rect(0, 0, 0, 0)
        var a = engine.mapFromItem(null, r.x, r.y)
        var b = engine.mapFromItem(null, r.x + r.width, r.y + r.height)
        return Qt.rect(Math.min(a.x, b.x), Math.min(a.y, b.y),
                       Math.abs(b.x - a.x), Math.abs(b.y - a.y))
    }
    readonly property bool videoShown: videoRect.width > 1

    function noteApp(text) {
        var list = appEvents.slice()
        list.push([Math.round((Date.now() - openedAt) / 1000), text])
        appEvents = list
    }

    function join(id, name, type) {
        if (active && id === channelId)
            return
        if (wanted)
            stop()
        channelId = id
        channelName = name
        channelType = type
        started = !(calls.revision >= 0 && calls.inCall(id))
        url = ""
        token = ""
        sessionId = ""
        captions = []
        wasRecording = false
        sessionError = ""
        pageState = {}
        joinSent = false
        commands = 0
        states = 0
        connectedAt = 0
        seconds = 0
        endText = ""
        notice = ""
        appEvents = []
        openedAt = Date.now()
        autoplay.active = true
        wanted = true
        calls.requestSession(id)
        publish()
    }

    // Which camera the web view gets: the front or the back one, by its
    // name when Sailfish names it, else the first (front) or the second.
    function cameraChoice(list) {
        var back = pageState.facing === "environment"
        var count = list && list.length !== undefined ? list.length : 0
        for (var i = 0; i < count; i++) {
            var item = list[i]
            var name = String(typeof item === "string" ? item
                                                       : (item && (item.name || item.label)) || "")
                    .toLowerCase()
            if (back && (name.indexOf("back") >= 0 || name.indexOf("rear") >= 0
                         || name.indexOf("primary") >= 0))
                return i
            if (!back && (name.indexOf("front") >= 0 || name.indexOf("secondary") >= 0))
                return i
        }
        return back && count > 1 ? 1 : 0
    }

    // Leaves the room, and lets the page go a moment later.
    function leave() {
        if (!wanted)
            return
        if (states > 0)
            command("leave")
        finish("")
    }

    function finish(text) {
        endText = text
        // While calls are being tested, a call of a minute or more leaves
        // its report (no names, ids or tokens) in Documents by itself.
        if (meter.running && meter.seconds >= 60) {
            var path = meter.save(report())
            notice = path.length > 0 ? qsTr("Saved: %1").arg(path) : ""
        }
        meter.running = false
        unloadTimer.restart()
        publish()
    }

    function stop() {
        unloadTimer.stop()
        wanted = false
        meter.running = false
    }

    // A command for call.js through the page's data-fjordtalk attribute.
    function command(name, args) {
        if (!web)
            return
        commands += 1
        var text = JSON.stringify({ n: commands, name: name, args: args || [] })
        var script = "document.documentElement.setAttribute('data-fjordtalk', "
                + JSON.stringify(text) + ")"
        var failed = function(error) {
            engine.noteApp(name + " not sent: " + String(error).slice(0, 120))
        }
        try {
            web.runJavaScript(script, undefined, failed)
        } catch (e) {
            web.runJavaScript(script)
        }
    }

    function tryJoin() {
        if (joinSent || url.length === 0 || pageState.phase !== "ready")
            return
        joinSent = true
        meter.running = true
        command("join", [url, token])
    }

    function readTitle(title) {
        title = String(title || "")
        var space = title.indexOf(" ")
        if (title.substring(0, space) !== "fjordtalk")
            return
        var value
        try {
            value = JSON.parse(title.substring(space + 1))
        } catch (e) {
            return
        }
        states += 1
        var before = pageState.phase
        pageState = value
        if (value.phase === "connected" && connectedAt === 0)
            connectedAt = Date.now()
        if (value.phase !== before)
            pagePhase(value.phase)
        tryJoin()
        publish()
    }

    function pagePhase(value) {
        if (value === "ended") {
            // Free servers end one-to-one calls after 40 minutes.
            finish(seconds >= 39 * 60 ? qsTr("The call ended. The server ends calls after 40 minutes.")
                                      : qsTr("The call ended."))
        } else if (value === "removed") {
            finish(qsTr("The host removed you from the call."))
        } else if (value === "dropped") {
            finish(qsTr("The connection to the call was lost."))
        } else if (value === "failed") {
            finish(qsTr("Could not join the call: %1").arg(pageState.error || ""))
        }
    }

    function speakingText(people) {
        var names = []
        for (var i = 0; i < people.length; i++) {
            if (people[i].speaking)
                names.push(people[i].self ? qsTr("You") : people[i].name)
        }
        if (names.length === 0)
            return ""
        if (names.length === 1)
            return qsTr("%1 is speaking").arg(names[0])
        return qsTr("%1 and %2 are speaking").arg(names[0]).arg(names[1])
    }

    function nameOf(userId, self) {
        if (self)
            return qsTr("You")
        var person = calls.revision >= 0 ? calls.person(userId) : {}
        return person.name || "…"
    }

    // As Mattermost Mobile: a caption shows for 5 seconds, one per person.
    function addCaption(userId, text) {
        var now = Date.now()
        var list = []
        for (var i = 0; i < captions.length; i++) {
            if (captions[i].user !== userId && now - captions[i].at < 5000)
                list.push(captions[i])
        }
        captionCount += 1
        list.push({ n: captionCount, user: userId, text: String(text).slice(0, 500), at: now })
        captions = list
        captionTimer.restart()
        publish()
    }

    // calls.current, for the pages, the bar and the cover.
    function publish() {
        if (!wanted && endText.length === 0 && sessionError.length === 0) {
            calls.current = {}
            return
        }
        var info = calls.revision >= 0 ? calls.callInfo(channelId) : {}
        var hostId = pageState.hostId || info.hostId || ""
        var myUser = ""
        var people = []
        var list = pageState.people || []
        for (var i = 0; i < list.length; i++) {
            var person = calls.revision >= 0 ? calls.person(list[i].user) : {}
            if (list[i].self)
                myUser = list[i].user
            people.push({ user: list[i].user, session: list[i].session, self: list[i].self,
                          muted: list[i].muted, speaking: list[i].speaking,
                          hand: list[i].hand > 0, handAt: list[i].hand, order: i,
                          host: list[i].user === hostId,
                          screen: list[i].screen === true, camera: list[i].camera === true,
                          name: nameOf(list[i].user, list[i].self),
                          avatarUrl: String(person.avatarUrl || "") })
        }
        // Raised hands first, the earliest first, as Mattermost does.
        people.sort(function(a, b) {
            if (a.handAt > 0 || b.handAt > 0)
                return (a.handAt || Infinity) - (b.handAt || Infinity)
            return a.order - b.order
        })
        var reactions = []
        var given = pageState.reactions || []
        for (var r = 0; r < given.length; r++) {
            reactions.push({ n: given[r].n, literal: given[r].literal, user: given[r].user,
                             name: nameOf(given[r].user, given[r].user === myUser) })
        }
        // As Mobile, everyone is told when a recording starts.
        var recording = pageState.recording === true || info.recording === true
        if (recording && !wasRecording)
            notice = qsTr("This call is being recorded.")
        wasRecording = recording
        var lines = []
        for (var c = 0; c < captions.length; c++)
            lines.push({ n: captions[c].n, text: captions[c].text,
                         name: nameOf(captions[c].user, captions[c].user === myUser) })
        calls.current = {
            channelId: channelId,
            channelName: channelName,
            channelType: channelType,
            phase: phase,
            active: active,
            inCall: inCall,
            muted: pageState.microphone !== "on" && pageState.microphone !== "starting",
            seconds: seconds,
            people: people,
            speakingText: speakingText(people),
            problem: sessionError || pageState.microphoneError || "",
            endText: endText,
            canPlayAudio: pageState.canPlayAudio !== false,
            notice: notice,
            handUp: pageState.handUp === true,
            hostId: hostId,
            isHost: myUser.length > 0 && myUser === hostId,
            recording: recording,
            transcribing: info.transcribing === true,
            captioning: pageState.captions === true || info.captioning === true,
            reactions: reactions,
            captions: lines,
            video: pageState.video || "",
            videoName: pageState.videoUser ? nameOf(pageState.videoUser, pageState.videoUser === myUser) : "",
            camera: pageState.camera || "off",
            cameraProblem: pageState.cameraError || "",
            facing: pageState.facing || "user",
            canCamera: canCamera
        }
    }

    // The test report, as 0.48's (docs/CALLS-TEST-0.48.md): no names, ids
    // or tokens.
    function report() {
        var s = pageState
        var lines = [
            "FjordTalk " + appVersion + " - call report (0.49)",
            "Calls " + calls.version + " (" + calls.transport + ")",
            "Date: " + Qt.formatDateTime(new Date(openedAt), "yyyy-MM-dd hh:mm"),
            "",
            "State: " + phase + (s.error ? " (" + s.error + ")" : "")
                + (sessionError ? " (" + sessionError + ")" : ""),
            "Page: states " + states + ", commands " + commands,
            "Browser supported by livekit-client: " + (s.supported ? "yes" : "no"),
            "Connected after: " + (s.connectMs >= 0 ? (s.connectMs / 1000).toFixed(1) + " s" : "-"),
            "First sound after: " + (s.firstAudioMs >= 0 ? (s.firstAudioMs / 1000).toFixed(1) + " s" : "-"),
            "Microphone: " + (s.microphone || "-") + (s.microphoneError ? " (" + s.microphoneError + ")" : ""),
            "People in the call: " + (pageState.people || []).length,
            "Reconnects: " + (s.reconnects || 0),
            "Sound held back by Gecko: " + (s.canPlayAudio === false ? "yes" : "no"),
            "",
            "Measured for: " + Math.floor(meter.seconds / 60) + " min " + (meter.seconds % 60) + " s",
            "App CPU (one core): now " + meter.appCpu.toFixed(0) + " %, average " + meter.appCpuAverage.toFixed(0) + " %",
            "Phone CPU (all cores): now " + meter.phoneCpu.toFixed(0) + " %, average " + meter.phoneCpuAverage.toFixed(0) + " %",
            "Memory: " + meter.memoryMb + " MB, peak " + meter.memoryPeakMb + " MB",
            "Battery: " + meter.batteryStart + " % -> " + meter.batteryNow + " %",
            "",
            "Events (seconds since joining):"
        ]
        var events = s.events || []
        for (var i = 0; i < events.length; i++)
            lines.push("  " + (events[i][0] / 1000).toFixed(1) + "  " + events[i][1])
        lines.push("", "App (seconds since joining):")
        for (var j = 0; j < appEvents.length; j++)
            lines.push("  " + appEvents[j][0] + "  " + appEvents[j][1])
        return lines.join("\n") + "\n"
    }

    // The microphone, and in a direct message the camera (0.52), for
    // FjordTalk's own page only.
    function answerDevices(request) {
        var devices = request.devices || {}
        var origin = String(request.origin || "")
        var wantsCamera = "camera" in devices
        var ownPage = origin.length === 0 || origin.indexOf("file") === 0 || origin === "null"
        if (!ownPage || (!("microphone" in devices) && !wantsCamera)
                || (wantsCamera && !canCamera)) {
            noteApp("device request refused")
            request.rejected()
            return
        }
        var choices = {}
        if ("microphone" in devices)
            choices.microphone = 0
        if (wantsCamera)
            choices.camera = cameraChoice(devices.camera)
        request.choices = choices
        noteApp(wantsCamera ? "camera allowed" : "microphone allowed")
        request.accepted()
    }

    onSecondsChanged: publish()

    Connections {
        target: calls
        onJoinRequested: engine.join(channelId, channelName, channelType)
        onLeaveRequested: engine.leave()
        onMuteRequested: engine.command("setMuted", [muted])
        onRaiseHandRequested: engine.command("raiseHand", [up])
        onCameraRequested: {
            if (engine.canCamera || !on)
                engine.command("setCamera", [on])
        }
        onSwitchCameraRequested: engine.command("switchCamera")
        onReactionRequested: engine.command("sendReaction", [name, unified, literal])
        onHostActionFailed: {
            engine.notice = errorText
            engine.publish()
        }
        onHostMuted: {
            if (channelId === engine.channelId && sessionId === engine.sessionId && engine.inCall) {
                engine.command("setMuted", [true])
                engine.notice = qsTr("The host muted you.")
                engine.publish()
            }
        }
        onHostLoweredHand: {
            if (channelId === engine.channelId && sessionId === engine.sessionId && engine.inCall) {
                engine.command("raiseHand", [false])
                engine.notice = qsTr("The host lowered your hand.")
                engine.publish()
            }
        }
        onHostRemoved: {
            if (channelId === engine.channelId && sessionId === engine.sessionId && engine.wanted) {
                engine.command("leave")
                engine.finish(qsTr("The host removed you from the call."))
            }
        }
        onCaptionReceived: {
            if (channelId === engine.channelId && engine.inCall)
                engine.addCaption(userId, text)
        }
        onStartAudioRequested: engine.command("startAudio")
        onReportRequested: {
            var text = engine.report()
            if (save) {
                var path = meter.save(text)
                engine.notice = path.length > 0 ? qsTr("Saved: %1").arg(path)
                                                : qsTr("The report could not be saved.")
            } else {
                Clipboard.text = text
                engine.notice = qsTr("The report was copied.")
            }
            engine.publish()
        }
        onSessionReady: {
            if (channelId !== engine.channelId || !engine.wanted)
                return
            engine.url = url
            engine.token = token
            engine.sessionId = sessionId
            engine.noteApp("session from the server")
            engine.tryJoin()
        }
        onSessionFailed: {
            if (channelId !== engine.channelId || !engine.wanted)
                return
            engine.sessionError = errorText
            engine.noteApp("no session")
            engine.finish(qsTr("Could not join the call: %1").arg(errorText))
        }
        // Names that came in later.
        onChanged: engine.publish()
    }

    Connections {
        target: Qt.application
        onStateChanged: {
            if (engine.wanted)
                engine.noteApp(Qt.application.state === Qt.ApplicationActive
                               ? "FjordTalk in front" : "FjordTalk in the background")
        }
    }

    CallMeter {
        id: meter
    }

    // Old captions go.
    Timer {
        id: captionTimer

        interval: 1000
        repeat: true
        running: engine.captions.length > 0
        onTriggered: {
            var now = Date.now()
            var list = []
            for (var i = 0; i < engine.captions.length; i++) {
                if (now - engine.captions[i].at < 5000)
                    list.push(engine.captions[i])
            }
            if (list.length !== engine.captions.length) {
                engine.captions = list
                engine.publish()
            }
        }
    }

    SoundEffect {
        id: ringBack

        source: Qt.resolvedUrl("../../sounds/ringback.wav")
        loops: SoundEffect.Infinite
    }

    onRingingBackChanged: {
        if (ringingBack)
            ringBack.play()
        else
            ringBack.stop()
    }

    // The phone stays awake during a call, also with the screen off.
    KeepAlive {
        enabled: engine.active
    }

    Timer {
        interval: 1000
        repeat: true
        running: engine.inCall
        onTriggered: engine.seconds = Math.round((Date.now() - engine.connectedAt) / 1000)
    }

    // Some time for "leave" to reach the room before the page goes.
    Timer {
        id: unloadTimer

        interval: 1500
        onTriggered: {
            engine.wanted = false
            engine.publish()
        }
    }

    // Gecko keeps sound back until the user taps the page itself, which
    // never happens here: let FjordTalk's web pages play sound. Loaded
    // apart, as Sailfish.WebEngine may be missing on some Sailfish OS
    // versions; the call page then offers "Start the sound".
    Loader {
        id: autoplay

        active: false
        source: "AutoplaySetting.qml"
        onStatusChanged: {
            if (status === Loader.Error)
                engine.noteApp("autoplay setting not available")
            else if (status === Loader.Ready)
                engine.noteApp("autoplay " + item.result)
        }
    }

    Loader {
        id: webLoader

        active: engine.wanted
        onStatusChanged: {
            if (status === Loader.Error) {
                engine.noteApp("web view could not be made")
                engine.sessionError = qsTr("The sound of the call could not be started.")
                engine.finish(engine.sessionError)
            }
        }
        // Out of sight below the pages; one pixel, as a WebView with no
        // size may not run at all. Where the call page wants it while it
        // shows video.
        x: engine.videoShown ? engine.videoRect.x : 0
        y: engine.videoShown ? engine.videoRect.y : engine.height - 1
        width: engine.videoShown ? engine.videoRect.width : 1
        height: engine.videoShown ? engine.videoRect.height : 1
        sourceComponent: Component {
            WebView {
                id: web

                active: true
                url: {
                    var made = calls.pageUrl().toString()
                    return made.length > 0 ? made : Qt.resolvedUrl("../../calls/call.html")
                }
                popupProvider: PopupProvider {
                    webrtcPermissionPopup: devicesRequest
                }
                onTitleChanged: engine.readTitle(title)
            }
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
                onTriggered: engine.answerDevices(request)
            }
        }
    }
}
