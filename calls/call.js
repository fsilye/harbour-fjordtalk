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
//   fjordtalk.setCamera(on)    - the user's camera (0.52);
//   fjordtalk.switchCamera()   - front or back camera;
//   fjordtalk.state()          - JSON.
// Video (0.52): the page shows one picture, full size on black: someone's
// screen share first, else the camera of the first other person who has it
// on, and the user's own camera small in the corner. The app shows the web
// view where the call page wants it (CallsWatcher.videoArea).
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
        handUp: false,     // the user's own hand
        hostId: "",        // from the room's metadata
        recording: false,
        captions: false,
        reactions: [],     // [{ n, user, literal, at }], the last 10 s
        video: "",         // what the big picture shows: "screen", "camera" or ""
        videoUser: "",     // whose it is (Mattermost user id)
        camera: "off",     // the user's camera: off, starting, on, failed
        cameraError: "",
        facing: "user",    // "user" (front) or "environment" (back)
        events: []         // [ms since join(), text]
    };
    var reactionCount = 0;
    var lastReaction = {}; // identity -> ms, for the rate limit

    // As Mattermost Mobile (app/constants/calls.ts).
    var REACTION_TIMEOUT = 10000;
    var REACTION_LIMIT = 20;
    var REACTION_MIN_INTERVAL = 200;

    function userOf(identity) {
        var parts = String(identity || "").split("___");
        return parts.length === 2 ? { user: parts[0], session: parts[1] }
                                  : { user: "", session: String(identity || "") };
    }

    // { host_id, recording, live_captions }; the last two may be objects
    // with start_at and end_at, or plain values.
    function readMetadata(text) {
        var data;
        try {
            data = JSON.parse(text || "{}") || {};
        } catch (e) {
            return;
        }
        function on(value) {
            if (value && typeof value === "object")
                return (value.start_at || 0) > (value.end_at || 0);
            return !!value;
        }
        if (typeof data.host_id === "string")
            state.hostId = data.host_id;
        state.recording = on(data.recording);
        state.captions = on(data.live_captions);
    }

    function addReaction(identity, emoji) {
        reactionCount += 1;
        state.reactions.push({
            n: reactionCount,
            user: userOf(identity).user,
            literal: emoji.literal || emoji.unified.split("-").map(function (hex) {
                return String.fromCodePoint(parseInt(hex, 16));
            }).join(""),
            at: Date.now()
        });
        if (state.reactions.length > REACTION_LIMIT)
            state.reactions.shift();
    }

    // As Mobile's isEmojiData().
    function validEmoji(emoji) {
        return emoji && typeof emoji.name === "string" && emoji.name.length > 0
            && emoji.name.length <= 128 && typeof emoji.unified === "string"
            && /^[0-9A-Fa-f]{1,6}(-[0-9A-Fa-f]{1,6})*$/.test(emoji.unified)
            && (emoji.literal === undefined
                || (typeof emoji.literal === "string" && emoji.literal.length <= 32));
    }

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

    // The big picture and the user's own small one.
    var shown = null;   // the track in #main
    var ownShown = null; // the track in #me
    function box(id) {
        var element = document.getElementById(id);
        if (!element) {
            element = document.createElement("div");
            element.id = id;
            document.body.appendChild(element);
        }
        return element;
    }
    function show(where, track, mirror) {
        var holder = box(where);
        while (holder.firstChild)
            holder.removeChild(holder.firstChild);
        if (!track)
            return;
        var element = track.attach();
        element.muted = true;
        element.setAttribute("playsinline", "");
        if (mirror)
            element.style.transform = "scaleX(-1)";
        holder.appendChild(element);
    }
    function videoOf(participant, source) {
        var publication = participant.getTrackPublication(source);
        return publication && publication.track && publication.isSubscribed !== false
               && !publication.isMuted ? publication.track : null;
    }
    function layout() {
        if (!room)
            return;
        var S = LK.Track.Source;
        var pick = null, kind = "", who = "";
        room.remoteParticipants.forEach(function (participant) {
            var screen = videoOf(participant, S.ScreenShare);
            if (screen && kind !== "screen") {
                pick = screen;
                kind = "screen";
                who = participant.identity;
            }
        });
        if (!pick) {
            room.remoteParticipants.forEach(function (participant) {
                var camera = videoOf(participant, S.Camera);
                if (camera && !pick) {
                    pick = camera;
                    kind = "camera";
                    who = participant.identity;
                }
            });
        }
        if (pick !== shown) {
            shown = pick;
            show("main", pick, false);
            if (pick)
                note(kind === "screen" ? "showing a screen share" : "showing a camera");
        }
        state.video = kind;
        state.videoUser = userOf(who).user;
        var publication = room.localParticipant.getTrackPublication(S.Camera);
        var own = publication && publication.track && !publication.isMuted ? publication.track : null;
        if (own !== ownShown) {
            ownShown = own;
            show("me", own, state.facing === "user");
        }
    }

    function setCamera(on) {
        if (!room)
            return;
        state.camera = on ? "starting" : "off";
        state.cameraError = "";
        room.localParticipant.setCameraEnabled(on, { facingMode: state.facing }).then(function () {
            state.camera = on ? "on" : "off";
            note(on ? "camera on" : "camera off");
            layout();
        }, function (error) {
            state.camera = "failed";
            state.cameraError = clean(error && error.message);
            note("camera failed: " + state.cameraError);
            layout();
        });
    }

    function switchCamera() {
        if (!room)
            return;
        state.facing = state.facing === "user" ? "environment" : "user";
        var publication = room.localParticipant.getTrackPublication(LK.Track.Source.Camera);
        if (!publication || !publication.track) {
            note("camera changed to " + state.facing);
            return;
        }
        publication.track.restartTrack({ facingMode: state.facing }).then(function () {
            note("camera changed to " + state.facing);
            ownShown = null;
            layout();
        }, function (error) {
            note("camera change failed: " + clean(error && error.message));
        });
    }

    function listen() {
        var E = LK.RoomEvent;
        room.on(E.Connected, function () {
            readMetadata(room.metadata);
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
        room.on(E.RoomMetadataChanged, function (metadata) {
            var wasRecording = state.recording;
            readMetadata(metadata);
            if (state.recording !== wasRecording)
                note(state.recording ? "recording started" : "recording stopped");
        });
        room.on(E.DataReceived, function (payload, participant, kind, topic) {
            if (topic !== "reaction" || !participant)
                return;
            var now = Date.now();
            if (now - (lastReaction[participant.identity] || 0) < REACTION_MIN_INTERVAL)
                return;
            lastReaction[participant.identity] = now;
            var data;
            try {
                data = JSON.parse(new TextDecoder().decode(payload));
            } catch (e) {
                return;
            }
            if (data && typeof data === "object" && validEmoji(data.emojiData))
                addReaction(participant.identity, data.emojiData);
        });
        room.on(E.ActiveSpeakersChanged, function (speakers) {
            state.speaking = speakers.length;
        });
        room.on(E.TrackSubscribed, function (track) {
            if (track.kind === "audio") {
                note("sound received");
                playTrack(track);
            } else {
                layout();
            }
        });
        room.on(E.TrackUnsubscribed, function (track) {
            if (track === shown)
                shown = null;
            track.detach().forEach(function (element) {
                element.remove();
            });
            layout();
        });
        [E.TrackMuted, E.TrackUnmuted, E.LocalTrackPublished, E.LocalTrackUnpublished,
         E.ParticipantDisconnected].forEach(function (name) {
            if (name)
                room.on(name, layout);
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
                videoCaptureDefaults: {
                    resolution: LK.VideoPresets.h540.resolution,
                    facingMode: "user"
                },
                // Full quality: a shared screen must be readable.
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
        setCamera: function (on) {
            setCamera(!!on);
        },
        switchCamera: function () {
            switchCamera();
        },
        // As Mobile: the hand's attribute holds when it went up, or nothing.
        raiseHand: function (up) {
            if (!room)
                return;
            state.handUp = !!up;
            room.localParticipant.setAttributes({ raised_hand: up ? String(Date.now()) : "" })
                .catch(function () {});
            note(up ? "hand raised" : "hand lowered");
        },
        sendReaction: function (name, unified, literal) {
            if (!room)
                return;
            var emoji = { name: name, unified: unified, literal: literal };
            if (!validEmoji(emoji))
                return;
            var data = new TextEncoder().encode(JSON.stringify({ emojiData: emoji,
                                                                 timestamp: Date.now() }));
            room.localParticipant.publishData(data, { reliable: true, topic: "reaction" })
                .catch(function () {});
            // publishData does not come back to the sender.
            addReaction(room.localParticipant.identity, emoji);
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
            var who = userOf(participant.identity);
            var attributes = participant.attributes || {};
            list.push({
                user: who.user,
                session: who.session,
                self: self,
                muted: !participant.isMicrophoneEnabled,
                speaking: !!participant.isSpeaking,
                hand: Number(attributes.raised_hand || "") || 0,
                screen: !!participant.isScreenShareEnabled,
                camera: !!participant.isCameraEnabled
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
        var now = Date.now();
        state.reactions = state.reactions.filter(function (reaction) {
            return now - reaction.at < REACTION_TIMEOUT;
        });
        copy.reactions = state.reactions.slice();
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
