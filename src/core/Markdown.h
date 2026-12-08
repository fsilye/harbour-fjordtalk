// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_MARKDOWN_H
#define FJORDTALK_MARKDOWN_H

#include <QString>

// Turns the Markdown of a chat message into Qt "StyledText" for a QML Label
// (textFormat: Text.StyledText). Covers what people write in chats:
// **bold**, *italic*, ~~strike~~, `code`, ``` code blocks ```, [links](url),
// bare URLs, "> " quotes, "- " / "* " lists and "#" headings, and emoji
// (:short_names: and Unicode) as Mattermost's emoji pictures (EmojiData).
// Everything else is shown as written, HTML-escaped.
namespace Markdown {

QString toStyledText(const QString &markdown);

// One line without "#", "> " or "- " in front: emphasis, code, links, emoji.
QString inlineText(const QString &text);

} // namespace Markdown

#endif // FJORDTALK_MARKDOWN_H
