#!/usr/bin/env python3
# Copyright (c) 2026 Frank Paul Silye
# SPDX-License-Identifier: Apache-2.0
"""Build FjordTalk's emoji data (emoji/emoji.json) from Mattermost's.

Input: Mattermost Mobile's app/utils/emoji/emoji.json (Copyright (c)
2015-present Mattermost, Inc., Apache-2.0). The output keeps what the emoji
picker and the message renderer need, in Mattermost's order: categories,
and per emoji its image name (the picture is served by every Mattermost
server at /static/emoji/<image>.png), category and short names. Skin-tone
variants and the skin-tone components are left out.

Usage: python3 tools/build-emoji-data.py <mattermost emoji.json>
"""

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# Mattermost's categories in the picker's order, with the emoji that stands
# for each in the category bar.
CATEGORIES = [
    ("smileys-emotion", "1f600"),
    ("people-body", "1f44b"),
    ("animals-nature", "1f43b"),
    ("food-drink", "1f354"),
    ("activities", "26bd"),
    ("travel-places", "1f697"),
    ("objects", "1f4a1"),
    ("symbols", "2764-fe0f"),
    ("flags", "1f3c1"),
    ("custom", "mattermost"),
]


def main():
    source = json.loads(Path(sys.argv[1]).read_text())
    index = {name: i for i, (name, _) in enumerate(CATEGORIES)}
    emojis = [[e["image"], index[e["category"]], e["short_names"]]
              for e in source
              if "skins" not in e and e["category"] in index]
    data = {
        "_license": "Emoji data from Mattermost Mobile (app/utils/emoji/emoji.json), "
                    "Copyright (c) 2015-present Mattermost, Inc., Apache-2.0. "
                    "Built by tools/build-emoji-data.py.",
        "categories": [{"key": key, "image": image} for key, image in CATEGORIES],
        "emojis": emojis,
    }
    out = ROOT / "emoji" / "emoji.json"
    out.parent.mkdir(exist_ok=True)
    out.write_text(json.dumps(data, ensure_ascii=False, separators=(",", ":")))
    print(f"{len(emojis)} emojis -> {out}")


if __name__ == "__main__":
    main()
