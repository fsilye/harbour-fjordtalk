// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Part of FingerprintCheckPage (a diagnostic, loaded with a Loader). Asks
// the device lock's own API whether the phone has a fingerprint sensor,
// how many fingers are enrolled and which ways of unlocking it has. This
// API is not allowed for Jolla Store (Harbour) apps, and the sandbox may
// refuse it; the point is to see what this phone answers. Remove this file
// (and its Loader) before a Jolla Store release.
import QtQuick 2.0
import org.nemomobile.devicelock 1.0 as DeviceLock

Item {
    id: probe

    signal report(string line)

    // Called once the page listens to report.
    function start() {
        answerTimer.start()
    }

    function describe() {
        report("org.nemomobile.devicelock 1.0: loaded")
        report("FingerprintSensor.hasSensor: " + sensor.hasSensor)
        report("FingerprintSensor.fingers.count: " + (sensor.fingers ? sensor.fingers.count : "none"))
        report("Authenticator.availableMethods: " + authenticator.availableMethods
               + " (1 = code, 2 = fingerprint, 3 = both)")
    }

    DeviceLock.FingerprintSensor {
        id: sensor
    }

    DeviceLock.Authenticator {
        id: authenticator
    }

    // The answers come over D-Bus; give them a moment.
    Timer {
        id: answerTimer

        interval: 1500
        onTriggered: probe.describe()
    }
}
