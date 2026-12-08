<!-- Copyright (c) 2026 Frank Paul Silye -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# The PDF viewer

`viewer.html` is FjordTalk's own page. `pdf.min.js` and `pdf.worker.min.js` are
unchanged copies from Mozilla's PDF.js (https://mozilla.github.io/pdf.js/),
Copyright 2023 Mozilla Foundation, Apache License 2.0 (`LICENSE.pdfjs`): the
folder `legacy/build/` of the npm package `pdfjs-dist` 3.11.174. That is the
last version that works as a plain script; later ones are JavaScript modules,
which a local page cannot load.
