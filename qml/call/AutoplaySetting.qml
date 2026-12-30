// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Lets FjordTalk's web pages play sound without a tap on the page (Gecko's
// autoplay rules), for the sound of a call (CallEngine). Loaded apart, so a
// Sailfish OS without Sailfish.WebEngine only loses this. result: "set" or
// why not.
import QtQuick 2.0
import Sailfish.WebEngine 1.0

Item {
    property string result

    Component.onCompleted: {
        try {
            WebEngineSettings.setPreference("media.autoplay.default", 0)
            WebEngineSettings.setPreference("media.autoplay.blocking_policy", 0)
            result = "set"
        } catch (e) {
            result = "not set: " + String(e).slice(0, 80)
        }
    }
}
