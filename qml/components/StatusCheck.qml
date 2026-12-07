// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

/*!
    StatusCheck - runs a check every 5 minutes, also while the phone sleeps,
    and at once when it is turned on. Invisible.

    Properties:
        active (bool)    - run the check.
        checker (object) - has a function check() and emits finished() when
                           the check is over, whatever the result; until
                           then the phone is kept awake.

    Example:
        StatusCheck {
            active: settings.meetingStatus
            checker: meetingStatus
        }
*/
import QtQuick 2.0
import Nemo.KeepAlive 1.2

Item {
    id: root

    property bool active
    property var checker

    BackgroundJob {
        id: job

        enabled: root.active
        triggeredOnEnable: true
        frequency: BackgroundJob.FiveMinutes
        onTriggered: root.checker.check()
    }

    Connections {
        target: root.checker
        onFinished: {
            if (job.running)
                job.finished()
        }
    }
}
