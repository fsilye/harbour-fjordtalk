// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// The sound of a Mattermost Calls 2.x call (LiveKit), for the stop point
// of docs/CALLS-PLAN.md (0.48). The app gets the room's address and token
// from the server (CallsWatcher.requestSession) and calls, through
// runJavaScript:
//   fjordtalk.join(url, token) - connects, with the microphone off;
//   fjordtalk.setMuted(muted)  - the microphone off or on;
//   fjordtalk.startAudio()     - when Gecko held back the sound;
//   fjordtalk.leave();
//   fjordtalk.state()          - JSON.
// The app reaches these through the page's title and an attribute, see
// publish() below.
// Room options as in Mattermost Mobile (app/products/calls/connection/
// livekit/connection.ts). Nothing here writes to the console. The events
// hold only states, times and counts; people() gives the app the user ids
// in the room, which the app turns into names and never puts in a report.
(function () {
    "use strict";

    var LK = window.LivekitClient && window.LivekitClient.Room ? window.LivekitClient : null;
    var room = null;
    var startedAt = 0;
    function supported() {
        try {
            return LK ? LK.isBrowserSupported() : false;
        } catch (e) {
            return false;
        }
    }
    var state = {
        phase: LK ? "ready" : "failed", // ready, connecting, connected, reconnecting, left, ended, removed, dropped, failed
        error: LK ? "" : "livekit-client did not load",
        supported: supported(),
        connectMs: -1,     // from join() until the room is connected
        firstAudioMs: -1,  // from join() until someone's sound plays
        microphone: "off", // off, starting, on, failed
        microphoneError: "",
        others: 0,         // other people in the room
        speaking: 0,       // people speaking now, the user too
        canPlayAudio: true,
        reconnects: 0,
        events: []         // [ms since join(), text]
    };

    function now() {
        return startedAt > 0 ? Date.now() - startedAt : 0;
    }

    // Without addresses or tokens, which an error message may carry.
    function clean(text) {
        return String(text || "").replace(/(access_token|token)=[^&\s]*/g, "$1=…")
                                 .replace(/wss?:\/\/\S+/g, "(address)")
                                 .slice(0, 160);
    }

    function note(text) {
        state.events.push([now(), clean(text)]);
        if (state.events.length > 300)
            state.events.shift();
    }

    function countOthers() {
        state.others = room ? room.remoteParticipants.size : 0;
    }

    function playTrack(track) {
        var element = track.attach();
        element.addEventListener("playing", function () {
            if (state.firstAudioMs < 0) {
                state.firstAudioMs = now();
                note("first sound plays");
            }
        });
        document.body.appendChild(element);
    }

    function listen() {
        var E = LK.RoomEvent;
        room.on(E.Connected, function () {
            state.phase = "connected";
            state.connectMs = now();
            countOthers();
            note("connected");
        });
        room.on(E.Reconnecting, function () {
            state.phase = "reconnecting";
            note("reconnecting");
        });
        room.on(E.Reconnected, function () {
            state.phase = "connected";
            state.reconnects += 1;
            note("reconnected");
        });
        // As Mattermost Mobile: the room deleted is the call ended for
        // everyone, removed is the host taking the user out.
        room.on(E.Disconnected, function (reason) {
            var R = LK.DisconnectReason || {};
            if (state.phase !== "left") { // not by leave()
                state.phase = reason === R.ROOM_DELETED ? "ended"
                            : reason === R.PARTICIPANT_REMOVED ? "removed" : "dropped";
            }
            note("disconnected, reason " + reason);
        });
        room.on(E.ParticipantConnected, function () {
            countOthers();
            note("someone joined (" + state.others + " others)");
        });
        room.on(E.ParticipantDisconnected, function () {
            countOthers();
            note("someone left (" + state.others + " others)");
        });
        room.on(E.ActiveSpeakersChanged, function (speakers) {
            state.speaking = speakers.length;
        });
        room.on(E.TrackSubscribed, function (track) {
            if (track.kind === "audio") {
                note("sound received");
                playTrack(track);
            }
        });
        room.on(E.TrackUnsubscribed, function (track) {
            track.detach().forEach(function (element) {
                element.remove();
            });
        });
        room.on(E.AudioPlaybackStatusChanged, function () {
            state.canPlayAudio = room.canPlaybackAudio;
            note(room.canPlaybackAudio ? "sound may play" : "sound held back by Gecko");
        });
        room.on(E.MediaDevicesError, function (error) {
            state.microphone = "failed";
            state.microphoneError = clean(error && error.message);
            note("microphone error: " + state.microphoneError);
        });
    }

    function setMicrophone(on) {
        if (!room)
            return;
        state.microphone = on ? "starting" : "off";
        room.localParticipant.setMicrophoneEnabled(on).then(function () {
            state.microphone = on ? "on" : "off";
            note(on ? "microphone on" : "microphone off");
        }, function (error) {
            state.microphone = "failed";
            state.microphoneError = clean(error && error.message);
            note("microphone failed: " + state.microphoneError);
        });
    }

    window.fjordtalk = {
        join: function (url, token) {
            if (!LK || room)
                return;
            startedAt = Date.now();
            state.phase = "connecting";
            note(state.supported ? "browser supported" : "livekit says: browser not supported");
            LK.setLogLevel("silent");
            room = new LK.Room({
                audioCaptureDefaults: {
                    autoGainControl: true,
                    echoCancellation: true,
                    noiseSuppression: true
                },
                publishDefaults: {
                    dtx: true,
                    red: true,
                    audioPreset: LK.AudioPresets.speech
                },
                adaptiveStream: false,
                dynacast: false
            });
            listen();
            room.connect(url, token).catch(function (error) {
                state.phase = "failed";
                state.error = clean(error && error.message);
                note("connect failed: " + state.error);
            });
        },
        setMuted: function (muted) {
            setMicrophone(!muted);
        },
        startAudio: function () {
            if (room)
                room.startAudio().then(function () {
                    state.canPlayAudio = room.canPlaybackAudio;
                });
        },
        leave: function () {
            if (!room)
                return;
            state.phase = "left";
            note("left");
            room.disconnect();
        },
        state: function () {
            return JSON.stringify(state);
        }
    };

    // The way to and from the app, which works whatever Sailfish's
    // runJavaScript() gives back: the state is put in the page's title
    // (WebView.title), with the last 40 events, and the app gives commands
    // in the data-fjordtalk attribute: {"n": count, "name": "join",
    // "args": [...]}. The attribute is removed at once, as join's carries
    // the token.
    // Everyone in the room, the user first: the Mattermost user id (the
    // LiveKit identity is "<user id>___<session id>"), muted, speaking.
    function people() {
        if (!room)
            return [];
        var list = [];
        function add(participant, self) {
            list.push({
                user: String(participant.identity || "").split("___")[0],
                self: self,
                muted: !participant.isMicrophoneEnabled,
                speaking: !!participant.isSpeaking
            });
        }
        add(room.localParticipant, true);
        room.remoteParticipants.forEach(function (participant) {
            add(participant, false);
        });
        return list;
    }

    function publish() {
        var copy = JSON.parse(JSON.stringify(state));
        copy.events = state.events.slice(-40);
        copy.people = people();
        var title = "fjordtalk " + JSON.stringify(copy);
        if (document.title !== title)
            document.title = title;
    }

    var lastCommand = 0;
    function onCommand() {
        var root = document.documentElement;
        var text = root.getAttribute("data-fjordtalk");
        if (text === null)
            return;
        root.removeAttribute("data-fjordtalk");
        var command;
        try {
            command = JSON.parse(text);
        } catch (e) {
            return;
        }
        if (!command || !(command.n > lastCommand) || command.name === "state")
            return;
        lastCommand = command.n;
        var run = window.fjordtalk[command.name];
        if (typeof run === "function")
            run.apply(null, command.args || []);
        publish();
    }

    new MutationObserver(onCommand).observe(document.documentElement,
                                            { attributes: true, attributeFilter: ["data-fjordtalk"] });
    setInterval(publish, 500);
    publish();
})();
