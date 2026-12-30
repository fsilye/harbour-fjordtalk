<!-- Copyright (c) 2026 Frank Paul Silye -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# The sound of calls

`call.html` and `call.js` are FjordTalk's own page for the sound of a
Mattermost Calls 2.x call. It runs in a web view that the user does not see
(CallTestPage), see docs/CALLS-PLAN.md.

`livekit-client.umd.js` is an unchanged copy of `dist/livekit-client.umd.js`
from the npm package `livekit-client` 2.22.3 (https://github.com/livekit/client-sdk-js),
Copyright LiveKit, Inc., Apache License 2.0 (`LICENSE.livekit`). It is the
version Mattermost Mobile uses. The package's sha512 checksum matched the one
in Mattermost Mobile's package-lock.json.
