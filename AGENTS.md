# Agent Guidelines & Engineering Standards

This document defines architectural boundaries, coding conventions, and workflow rules for AI agents and contributors working on this Qt/QML codebase. All changes must strictly adhere to these guidelines.

---

## 0. Project Facts (FjordTalk)

- **What:** FjordTalk (`harbour-fjordtalk`), a Mattermost client for Sailfish OS, based on the official [Mattermost Mobile](https://github.com/mattermost/mattermost-mobile) app.
- **License:** Apache-2.0, the same as Mattermost Mobile. Every source file starts with `// Copyright (c) 2026 Frank Paul Silye` and `// SPDX-License-Identifier: Apache-2.0`. A file that follows a specific Mattermost Mobile source file names it (path + "Copyright (c) 2015-present Mattermost, Inc., Apache-2.0") in its header. Keep `NOTICE` up to date.
- **Forbidden sources:** never copy, adapt or look at code from [harbour-mattermost](https://gitlab.com/sashikknox/harbour-mattermost) or from ChatMatters (which is derived from it), nor from the `enterprise/` folder of [mattermost-plugin-agents](https://github.com/mattermost/mattermost-plugin-agents) (Mattermost Source Available License; the rest of that plugin is Apache-2.0). Mattermost Mobile is the reference; port its behaviour to C++/QML.
- **Toolchain:** Sailfish OS SDK (`sfdk`), CMake, **Qt 5.6** (the Sailfish OS system Qt), C++17, Silica. Qt 5.6 has no `QStringView`, `QRandomGenerator`, `QOverload` or `QNetworkRequest::setTransferTimeout`; pass `const QString &` instead of `QStringView`, and use `<random>` for random numbers.
- **Versioning:** new features bump the minor version (0.1 → 0.2), fixes add a patch level (0.2 → 0.2.1). Every version updates `Version:` in `rpm/harbour-fjordtalk.spec` and adds an entry at the top of `rpm/harbour-fjordtalk.changes`.
- **Translations:** English source strings with `qsTr()`/`tr()`; every new string also goes into `translations/harbour-fjordtalk.ts` and `translations/harbour-fjordtalk-nb.ts` (Norwegian Bokmål).

### License (Apache-2.0 only)

- All FjordTalk code is written under the Apache License 2.0. Every new file that can hold a comment (C++, QML, Python, CMake, YAML, spec, .desktop, qmldir, .ts, SVG) starts with `Copyright (c) 2026 Frank Paul Silye` and `SPDX-License-Identifier: Apache-2.0`.
- Never copy code from harbour-mattermost, ChatMatters or anything derived from them, nor from sources under another license (GPL, LGPL, MIT, unlicensed snippets). Mattermost Mobile (Apache-2.0) may be followed; name the source file it follows in the header, as `Session.h` does, and keep `NOTICE` up to date.
- Use only system theme icons (`image://theme/...`) or artwork made for FjordTalk; do not bundle third-party images, fonts or emoji sets.

### Directory layout

| Path | Contents |
|---|---|
| `src/core/` | Pure helpers with no QObject state: `ServerUrl` (address normalising), `Pkce` (SSO code challenge), `Sso` (login URLs, callback parsing), `LoginOptions` (which login methods a server offers), `Channel` (channel JSON, sections and sort order), `Post` (message JSON), `Agent` (AI agent JSON), `Skill` (skill JSON), `PostPriority` (a message's priority in JSON), `Draft` (unsent message JSON), `ScheduledPost` (scheduled message JSON and its line in the chat list), `DownloadName` (safe and free names for saved files), `SidebarCategory` (chat list category JSON, moving chats), `Markdown` (message Markdown → Qt StyledText), `MarkdownDocument` (a Markdown file → blocks), `PdfPageWriter` (a PDF → a web page with PDF.js), `UserDetails` (user JSON → the `details` map of ChannelInfo and MyProfile), `ChannelName` (display name → valid channel URL name), `CompletionWord` (the `@name`, `~channel` or `:emoji` at the cursor of a text box; QML type), `ICalendar` (reading iCalendar text), `WorkingHours` (Nextcloud's VAVAILABILITY → is it working hours now), `CalendarEvents` (events → the times of meetings), `DavXml` (WebDAV multistatus replies), `ShareRules` (what a Nextcloud server allows for public links), `ApiError` |
| `src/network/` | `ApiClient` – the only place that talks HTTP to the Mattermost REST API (v4); `NextcloudClient` – the only place that talks HTTP to Nextcloud (login flow, CalDAV, WebDAV, OCS); `WebSocketClient` – FjordTalk's own small RFC 6455 client on QSslSocket; `FileDownload` – saves one reply as a file; `AccountClients` – one `ApiClient` per account, for asking every logged-in server without touching the active one; `UserDirectory` – shared cache of usernames and profile picture addresses by user id (`POST /api/v4/users/ids`); `AuthorizedNetworkFactory` – the QML engine's network access, adds the session token to requests for the user's server only |
| `src/auth/` | `Session` (login flow and the active account, exposed to QML as `session`), `Account`, `AccountStore` (accounts, tokens and the SSO challenge in `settings.conf`), `NextcloudAccount` (`nextcloud`; the browser login to one Nextcloud server) |
| `src/models/` | List models for QML: `AccountsModel` (`accounts`, plus the filtered views `loggedInServers` and `savedServers` made in `main.cpp`), `TeamsModel` (`teamsModel`), `ChannelsModel` (`channelsModel`; one team at a time, filled by `load(teamId)`), `PostsModel` (`postsModel`; one channel at a time, `load(channelId)`, `send(markdown, fileIds)`; a second one, `threadPosts`, has the open thread, `loadThread()`), `SavedMessagesModel` (`savedMessages`; the active server's saved messages with their chats), `ChannelInfo` (`channelInfo`; details for `ChannelInfoPage` as a `details` map), `ChannelFilesModel` (`channelFiles`; files shared in a group message), `FileDownloads` (`fileDownloads`; saves the files of messages to Downloads and opens them), `DocumentView` (`documentView`; the PDF or Markdown file being read), `ChannelConversion` (`channelConversion`; group message → private channel), `ChannelMembersModel` (`channelMembers`; a channel's members, Administrators then Members, with profile pictures), `NextcloudFilesModel` (`nextcloudFiles`; one folder of the user's files in Nextcloud), `NextcloudShare` (`nextcloudShare`; makes a public link), `MyProfile` (`myProfile`; the user and their status for `AboutMePage`), `UnifiedUnreadsModel` (`unifiedUnreads`), `LatestMention` (`latestMention`, `latestAllMention`, `latestKeywordMention`; the cover's latest mention of the user, of @all/@here/@channel and of the user's keywords), `NextcloudCalendars` (`nextcloudCalendars`; the user's calendars in Nextcloud and which count as meetings), `EmojiModel` (`emojiModel`, the emoji picker), `SuggestionsModel` (`suggestions`; what can complete the word being written), `AgentsModel` (`agentsModel`; the server's AI agents and the chosen one), `AgentChat` (`agentChat`; the conversation with it, with its messages in a third `PostsModel`, `agentPosts`), `SkillsModel` (`skills`; the agents' skills the user may run), `PeopleSearch` (`peopleSearch`; people to start a chat with, the chosen ones on top), `ChannelDirectory` (`channelDirectory`; a team's public channels to join) |
| `src/sync/` | `Notifications` (`notifications`): which notifications the phone shows, with one `AccountAlerts` per server; `TypingWatcher` (`typingWatcher`): the open chat's live connection for messages, "is typing", drafts and agents' answers; `AgentAnswers` (`agentAnswers`): what AI agents are writing right now; `Summaries` (`summaries`): asks an agent to sum up a chat or thread; `Rewriter` (`rewriter`): asks an agent to rewrite the message being written; `DraftSync` (`drafts`): the unsent messages, synced with the server; `ServerFeatures` (`serverFeatures`): which optional features the server has turned on; `ScheduledPosts` (`scheduledPosts`): the messages the server sends later; `CategorySync` (`chatCategories`): the chat list's categories, synced with the server; `SavedPosts` (`savedPosts`): which messages are saved; `ServerStatuses` (`serverStatuses`): sets what comes from Nextcloud on every logged-in server, with one `AutoAway` (Online/Away) and one `CustomStatus` each; `NextcloudStatus` (`nextcloudStatus`): the Mattermost status by working hours and absence in Nextcloud; `MeetingStatus` (`meetingStatus`): the custom status In a meeting by the Nextcloud calendars; `ChatStarter` (`chatStarter`): opens a direct or group message with the people chosen; `ChannelActions` (`channelActions`): joins, creates and leaves channels |
| `src/platform/` | Sailfish OS integration: `UrlHandler` (`urlHandler`) receives `mmauth://` URLs from the system over D-Bus; `AppSettings` (`settings`) holds the Settings page choices; `FreezeWatcher` writes the main thread's call stack to `freeze.log` when it stops responding |
| `qml/components/` | The component library: reusable, backend-free Silica controls (`ErrorLabel`, `OrSeparator`, `ParagraphLabel`, `LineIcon`, `Glow`, `PageHint`, `ServerAddressField`, `PillButton`, `AppBrand`, `HeroIcon`, `ServerDelegate`, `TeamDelegate`, `ChannelDelegate`, `ChannelEntryDelegate`, `AgentDelegate`, `AgentReminder`, `CategoryHeader`, `PostDelegate`, `PriorityLabel`, `ChatBubble`, `ReactionBadge`, `ActionSheet`, `PostAttachment`, `AttachmentStrip`, `DraftKeeper`, `DaySeparator`, `Avatar`, `CountBadge`, `ChatInput`, `SuggestionList`, `FormatButton`, `CoverMention`, `SearchBar`, `MemberDelegate`, `DocumentHeader`, `DocumentStatus`, `DocumentBlock`, `DocumentTable`, `FileIcon`, `FileDelegate`, `SavedMessageDelegate`, `StatusCheck`, `SystemNotifications`) and the `FontScale` singleton. Every component is listed in `qml/components/qmldir` |
| `qml/pages/` | Pages and dialogs; these may use `session` and models |
| `qml/cover/` | Cover page (unreads, latest mention, latest @all/@here/@channel, latest keyword) |
| `icons/`, `qml/images/logo.png` | Generated by `tools/render-icon.py` – edit the script, not the PNGs |
| `pdf/` | The PDF viewer: `viewer.html`, and unchanged files from PDF.js (see `pdf/README.md`) |
| `qml/images/icon-*.png`, `icons/glyphs/` | FjordTalk's own line icons (server, team, agent, ...), generated by `tools/render-glyphs.py`; shown with `LineIcon`, which tints them like system icons |
| `rpm/` | Spec file and changelog |

### Text size (Normal, Large, Huge, Gigantic)

- Always use `Theme.fontSize*` for text; it follows the user's system text size. Never use the `…Base` sizes except via `FontScale`.
- A component in `qml/components/` that uses `FontScale` must have `import "."`: QML singletons are not visible through the implicit import of a component's own folder, and `FontScale.factor` is then undefined (sizes silently become 0).
- Anything sized next to text (icons, avatars, row heights) must grow with it: multiply by `FontScale.factor`, or size rows from their text (`Math.max(Theme.itemSize…, texts.height + 2 * Theme.paddingMedium)`).
- `FontScale.category` (`normal`, `large`, `huge`, `gigantic`) is an estimate - never hide content or branding with it (the login logo vanished on a real phone that way). Prefer scrolling pages.
- Wrap or truncate labels (`wrapMode` / `truncationMode`); give buttons a `preferredWidth`.

### Sailjail

`Permissions=Internet;WebView;Pictures;Videos;Documents;Downloads;MediaIndexing` (the last five for the pickers; `Downloads` also for saving files from a chat). D-Bus name: `io.github.fsilye.harbour-fjordtalk` (= OrganizationName.ApplicationName), interface `io.github.fsilye.fjordtalk`, object `/`.

### Login flow (mirrors Mattermost Mobile)

1. `GET /api/v4/config/client?format=old` and `/api/v4/license/client?format=old` → `LoginOptions` decides which of the password form and SSO buttons (SAML, GitLab, Google, Entra ID/Office 365, OpenID) to show.
2. Password login: `POST /api/v4/users/login`; the session token is in the `Token` response header. The error id `mfa.validate_token.authenticate.app_error` opens `MfaDialog`, which repeats the login with `token`.
3. SSO runs either in the system web browser (`BrowserLoginPage`, `Qt.openUrlExternally`) or inside the app (`SsoPage`, Sailfish WebView). The server's `MobileExternalBrowser` client-config flag decides which (`session.ssoInBrowser`, read-only; there is no user switch). The browser returns through `harbour-fjordtalk.desktop` (`MimeType=x-scheme-handler/mmauth`, `X-Maemo-Service/-Object-Path/-Method`, `ExecDBus`) → `UrlHandler::openUrl` → `Session::completeSso`. Pasting the `mmauth://` address from the clipboard is the fallback. The PKCE challenge and its server are saved by `AccountStore` so the login survives an app restart. Both pages open `/oauth/<provider>/mobile_login` or `/login/sso/saml?action=mobile` with `redirect_to=mmauth://callback` and a PKCE challenge. The callback carries `login_code` (exchanged at `POST /api/v4/users/login/sso/code-exchange`) or, on old servers, `MMAUTHTOKEN`. `srv` must match the server.
4. `GET /api/v4/users/me` confirms the token; teams come from `GET /api/v4/users/me/teams`.

### Chat list

`GET /api/v4/users/me/teams/{team_id}/channels` returns the team's channels plus the user's direct (`D`) and group (`G`) messages; deleted channels are dropped, and public/private channels are kept only when `GET /api/v4/users/me/teams/{team_id}/channels/members` lists them (the user is a member). Of the read direct/group messages only the `ChannelsModel::MaxDirectMessages` (10) most recent are kept, before partner names are fetched; unread ones are always kept. Sections, in order: Unreads (anything with unread messages), Public channels (`O`), Private channels (`P`), Direct messages (`D` and `G`). Channels sort by name, direct messages by `last_post_at`, newest first. A direct channel is named `<user id>__<user id>`; the partner's username comes from `UserDirectory`. `ChannelsModel` and `PostsModel` need the own user id (`Session::userId`, set from `main.cpp` on login, where `UserDirectory` is also cleared).

### Accounts (several servers)

- Settings live in `QStandardPaths::AppConfigLocation` + `/settings.conf` (`~/.config/io.github.fsilye/harbour-fjordtalk/`). Never use a default-constructed `QSettings`: its file is outside the folder Sailjail lets the app write, and writes fail silently.
- One `Account` per server (server, site name, username, user id, login id, token). Logging out clears only the token, so the server stays saved for a quick login.
- `Session` runs the login flow on its own `ApiClient`; only a finished login touches the shared `ApiClient` used by the models (and `AuthorizedNetworkFactory`). `switchTo(id)` makes an account active at once and checks its token with `/users/me` in the background; a 401 logs that account out and moves on.
- `Session::accountChanged` resets the models (`main.cpp`) and rebuilds the page stack (`harbour-fjordtalk.qml`): LoginPage with no account, TeamsPage with one, ServersPage + TeamsPage with several.

### Drawn-to-design elements

The login / Add server page follows `07-1-add-server` (Pictures/Mockups). The app logo there and the large server / team icons above the lists on ServersPage and TeamsPage are all `HeroIcon` (256 × 256 × `Theme.pixelRatio`, 128 × `Theme.pixelRatio` below the page top, in a `Glow`), placed in the list header so they scroll away. Only the app logo has the glow; the server and team icons use `glow: false`. Its elements are FjordTalk components (`AppBrand`, `ServerAddressField`, `PillButton`, `LineIcon`) built from plain QtQuick items and small shaders, not Silica `TextField`/`Button`/`HighlightImage` styling, whose look and properties vary between Sailfish OS versions. They take every color from `Theme`, so they follow the ambience; check light ambiences with `Theme.colorScheme === Theme.DarkOnLight`.

### Unified Unreads and Settings

- `AppSettings::unifiedUnreads` (saved in `settings.conf`, switched on SettingsPage under the heading Unified Unreads) puts `UnifiedUnreadsPage` first in the page stack: Unified Unreads → Servers (several servers) → Teams (`homePages()` in `harbour-fjordtalk.qml`). The stack is rebuilt when the user leaves Settings (`homeOutdated`, `pageStack.busy`).
- SettingsPage has, in this order: Unified Unreads, Notifications, Drafts, Cover, Nextcloud; Log out of Nextcloud is always the very last. Descriptions are at most 2-3 lines at the normal text size; details belong in the README. A Nextcloud option says what it needs on the server (OCS API, CalDAV). Options in Cover and Nextcloud are `Theme.paddingLarge` apart. What is switched elsewhere (the rich text editor) is not repeated here.
- `UnifiedUnreadsModel` asks every logged-in account with an `ApiClient` of its own (never the shared one): `/users/me/teams`, then per team its channels and `/channels/members` (`Channel::joinedOnly` gives the unread counts), then `/users/ids` for direct-message names. Direct messages appear in every team and are listed once. Sections use `Channel::kind()` (public, private, direct - ignoring unread). It reloads whenever its page becomes active. As the first page of the stack (`!pageStack.previousPage(page)`, asked when needed) it attaches the next home page (Servers, or Teams with one server) whenever it becomes active and has none (deferred with a Timer, as the stack may still be building): pushed pages are destroyed once navigated back from, so without this there is no way onwards after swiping back or after the cover opened it.
- Tapping a chat calls `requestOpen`, which defers to the next event-loop turn and emits `openRequested`; `app.openChat` pushes `ChatPage` at once on the active server, or remembers it (`pendingChat`), switches account and pushes it after the rebuild.
- The page stack is only rebuilt from `homeTimer` (interval 0), never directly in a signal handler: the signals come from taps, and destroying the tapped page inside its own handler breaks the app.

### Unread counts

- While ChannelsPage is on screen and the app in front, a 10-second timer calls `channelsModel.refresh()`: the same requests as `load()` (sharing `m_request`, so a `load()` wins), no busy state and no error; `merge()` updates changed rows in place, and first replaces only the rows between the first and last difference (`replaceRows()`), so the list keeps its scroll position. (The first 0.7.5, live sync over a WebSocket, crashed and was reverted - its code is in the history: 6568159, 577fc8a, bf0fb5a.)

Unread = channel `total_msg_count` − member `msg_count` (`Channel::applyMembership`); mentions = member `mention_count`. Opening a chat calls `channelsModel.markViewed(id)`: `POST /api/v4/channels/members/me/view` and the count is cleared in the list. Everything with unread messages is in the section Unreads (`Channel::UnreadCategory`, most recent first), unless it has a draft (see Drafts); `MaxDirectMessages` limits only the read direct messages. `ChannelsPage` calls `channelsModel.reorder()` when it becomes active again, which moves read chats back to their sections - never reset the model from a delegate's own click handler.

### Channel info page

`ChatPage` attaches `ChannelInfoPage` with `pageStack.pushAttached` when it becomes active, so a left swipe opens it. `ChannelInfo::load` reads `GET /api/v4/channels/{id}`, then `/channels/{id}/stats` (member count) or, for a direct message, `GET /api/v4/users/{partner id}`.

### Message input

- `ChatInput`: a three-line text box (plain QtQuick `TextEdit` in a `Flickable`, so its height and scrolling are under our control) with a send button. `setRich(true)` sets ChatInput's own `rich` flag; the `TextEdit`'s `textFormat` and the toolbar both follow that flag (never read the mode back from `textFormat`). The toolbar is a plain `Row` of `FormatButton`s right above the box (H, B, I, link, bulleted / numbered list), shrinking the buttons to fit. It imports QtQuick 2.6 for `TextEdit.textDocument`, `length` and `getText` (revisioned properties).
- `RichTextHelper` (C++, QML type `FjordTalk 1.0 RichTextHelper`) works on the editor's `QTextDocument`: bold / italic on the selection, or as the typing format for new text (applied in `contentsChange`); headings 1-3 as a block property plus larger bold text; lists with `QTextList`; links as anchors. `toMarkdown()` turns the document into Mattermost Markdown (`#`, `**`, `_`, `[text](url)`, `- `, `1. `). Switching rich → simple keeps the formatting as Markdown text.
- ChatPage: the input area is its own `SilicaFlickable` at the bottom with the `PushUpMenu` (rich text editor on/off, Schedule message, Message priority, Share from Nextcloud, Take a photo or video, Send media, Send file), so the menu opens below the text box at the very bottom of the screen. The `Flickable`s inside `ChatInput` are only `interactive` when their content overflows; otherwise they would take every drag and the push-up menu could not be opened.
- The editor choice is `AppSettings::richTextEditor` (the push-up menu in a chat, not in Settings); ChatPage applies it with `chatInput.setRich()` on opening and when it changes.

### Suggestions while writing

- `CompletionWord` finds the word at the cursor: `@` and `~` unless a word character comes before them, `:` after a space and with two letters. Unlike in Mattermost Mobile a name ends at a space, so that nothing is suggested for the text after a finished mention. The keyboard holds the word back until it is finished (preedit); it is then not in `TextEdit.text`, and Qt 5.6 has no `preeditText`, so it is read from the layout of the text block. `cursorRectangleChanged` is the signal that also comes when only that changes.
- ChatInput's `wordTrigger` and `wordTerm` are aliases: a binding would still have the old value in `onWordChanged`, and the search would be a letter behind.
- `SuggestionsModel`: `GET /users/autocomplete?in_team=&in_channel=&name=&limit=` gives `users` (in the chat) and `out_of_channel`; the server refuses `in_channel` without `in_team`, also for direct messages, so ChatPage has the `teamId` of the chat list, or the model asks for the channel's team (any of the user's for a direct message). `GET /teams/{id}/channels/autocomplete?name=` gives channels. Emojis come from `EmojiData::search()`.
- Tapping a suggestion changes the text and so the search. `search()` therefore never changes the rows itself, only its timer does (no model reset in a tap handler).
- `complete()` first makes the keyboard hand over the word, then replaces it with a `QTextCursor`: `TextEdit.insert()` reads the text as HTML in the rich text editor and drops the space after the name.
- `SuggestionList` lies over the messages instead of in the input area, so that the messages do not move.
- EditMessagePage has no suggestions: Silica's `TextArea` does not show its text document.

### AI agents

- Reference: Mattermost Mobile (`app/products/agents`). The server part is the plugin Mattermost Agents, `/plugins/mattermost-ai`. Everything goes through the user's own server: FjordTalk never talks to an AI service and has no keys.
- A user chooses an **agent**, not a model: the administrator gives each agent its model, and `PUT /agents/{id}` would change it for everyone, so never use it. `AgentsModel::load()` asks `GET …/ai_bots` (404: no agents, and the chat list has no row), then for the models `GET …/agents` (by the bot's name; the configuration's id is another one), for agents without a model of their own `GET …/services` (only for those who manage agents), then `GET /api/v4/agents` (the kind of service). Older plugins lack some of these; the second line is then empty. Never read other fields of the configurations.
- The choice is the preference `{category: "agents", name: "selected_agent", value: <bot's user id>}`; without one the default agent counts, then the first.
- The conversation is a thread in the direct chat with the agent (`POST /channels/direct`): `PostsModel::startThread()` is an empty thread that the next message starts (`threadStarted`), later ones have it as `root_id`. `AgentChat` remembers the thread of each agent until the app is closed.
- The agent's answer is an empty message of type `custom_llmbot`. Its text comes as `custom_mattermost-ai_postupdate` (`post_id`, `next` = the whole text so far, `control`) → `TypingWatcher::agentEvent` → `AgentAnswers`; the message itself is edited just before `control: "end"`. Delegates show `agentAnswers.show(postId, html)` for posts with the role `agent`, depending on `agentAnswers.revision`, also in ChatPage. Changes are gathered for 120 ms.
- Events can be lost: without a word for 5 minutes, or 20 seconds after a new connection, an answer is taken as finished and the message shown as the server has it. A later event brings it back.
- `POST …/post/{id}/stop` and `/regenerate` take no body at all, not even `{}` (`ApiClient::postEmpty()`). The reply to `regenerate` may come only when the answer is written, so an error counts only when no event has come.
- A pending tool call without `would_auto_execute` waits for the user; so does `approval_state` `call` or `result` of the last turn in `GET …/conversations/{id}` (`AgentAnswers::check()`, for answers from earlier). FjordTalk only tells so; approving is not made yet.
- AgentPage: the newest message grows upwards in the bottom-to-top list, so `keepPlace()` moves the view along when the user reads further up.
- Skills (formerly "custom prompts"; Mattermost Mobile has none, so the reference is the plugin's webapp `custom_prompts_dropdown.tsx` and `api/api_custom_prompts.go`): `GET …/custom-prompts` (404: none; the server leaves out others' public skills without Enterprise), `GET …/custom-prompts/pins` (ids), `POST …/custom-prompts/{id}/render` with `{channel_id, bot_id}` → `{rendered}`. The server fills in the variables; never render templates in the app. In AgentPage a tap (and a pinned button) sends the rendered text at once through `runSkill(text)`, like the webapp's agent chat; "Edit before sending" (SkillsPage `sends`) and ChatPage use `useSkill(text)`, which puts it after what is written, with `@<agent>` first outside the agent's direct chat (`AgentsModel::isAgentChat`). Sending a skill leaves the user's own unsent text in the input (`sendingInput`). Only the latest `render()` counts; the pages listen only while they asked (`renderingHere`, SkillsPage being open).
- An agent that reads a skill calls the tool `load_skill`; AgentAnswers shows "Reading a skill...".
- Agents in other chats: an `@agent` makes it answer in that chat's thread; the server decides (Professional or higher). `SuggestionsModel` puts the agents of `AgentsModel` first for "@" (kind `agent`, by username or name, any case), and drops a person who is also an agent.
- The mention reminder (plugin `conversations/agent_mention_reminder.go`, Mobile `agent_mention_reminder_post`): an `ephemeral_message` event whose post has the prop `type: "custom_agent_mention_reminder"` with `bot_username`, `bot_display_name`, `target_post_id`. The post's own `type` is `system_ephemeral`, so read the prop. `TypingWatcher` passes it on as "ephemeral"; `PostsModel` takes only valid reminders (`AgentReminder`, role `reminder`), never counts them as replies, and a reload drops them, as in Mattermost. `AgentReminder.qml` shows it; `AgentAnswers::loopIn()` posts `…/post/{target}/loop_in_agent?botUsername=` with no body, and `loopInState()` keeps "busy", "done" or "failed" per reply until the user changes. Other ephemeral messages are not shown yet.
- The message menu of an answer the user asked for (`llm_requester_user_id`, role `asked`): "Stop the answer" while it is written; "Regenerate the answer" when it is finished, `regenerable` and in a direct chat, as Mattermost Mobile (`showRegenerateButton` needs `isDM`).
- Summaries (Mobile `channel_summary_sheet` and `actions/remote/channel_summary.ts`; the plugin's `api/api_channel.go` and `api/api_post.go`): `Summaries` posts `…/channel/{id}/analyze?botUsername=` with `{analysis_type: "summarize_channel"}` plus `days`, `since`/`until` (ISO, whole days in UTC, as Mobile), or `unreads_only` and `since` = when the user last read the chat; `prompt` and `team_id` when there are any. A thread: `…/post/{root}/analyze` with `{analysis_type: "summarize_thread"}`. Both answer `{postid, channelid}`: a new root message in the direct chat with the agent, which `AgentChat::showConversation()` opens as the agent's conversation. Not `…/interval`: it ignores `prompt`. `ChannelsModel::unreadSince()` keeps the chat's `last_viewed_at` from before `markViewed()`, as opening a chat marks it read. One request at a time; a page reacts to `started` only when it asked. `SummarizePage` (ChatPage's push-up menu) gives way to AgentPage with `pageStack.replace()`; "Summarize the thread" (message menu) pushes AgentPage. Neither is offered in the direct chat with an agent.
- Rewriting (Mobile `hooks/use_rewrite.ts`, `client/rest.ts`, `screens/rewrite_options`): `Rewriter` posts the core server's `/api/v4/posts/rewrite` with `{message, action, custom_prompt, agent_id}`; actions `shorten`, `elaborate`, `improve_writing`, `fix_spelling`, `simplify`, `summarize`, `custom`. The answer is `{rewritten_text}`; a text in quotes is a JSON string and is decoded. An empty message with an instruction makes the agent write one. Translating is `custom` with an English instruction naming the language (`Qt.locale().nativeLanguageName`). RewritePage shows the suggestion before ChatPage's `useRewrite()` replaces the text; ChatPage keeps the old text for "Undo the rewrite" until the message is sent. Leaving RewritePage cancels its request.
- New chats: ChannelsPage's pulley "New message" → `NewChatPage` (`teamId`). `PeopleSearch.search(words, teamId)` lists the team's people with no words (`GET /api/v4/users?in_team=…&active=true`, 100) and else asks `POST /api/v4/users/search` `{term, allow_inactive: false, limit: 100}` (anyone the user may see; the server applies RestrictDirectMessage), 300 ms after the last key; a late answer is ignored. The user, deactivated (`delete_at`) and remote (`remote_id`) users are left out; bots are marked. Chosen people stay on top while searching, at most `MaxChosen` = 7 (a group message has at most 8 members). `ChatStarter.start(ids)`: one → `POST /api/v4/channels/direct` `[me, id]`, more → `POST /api/v4/channels/group` `[me, ...ids]`; the server returns the existing chat when there is one. Then `PUT /users/me/preferences` `direct_channel_show` (name: the other user) or `group_channel_show` (name: the channel) = "true", as Mattermost's apps do, so a closed chat comes back on all devices. NewChatPage replaces itself with ChatPage (a direct message is named after the other username, a group by the server's `display_name`) and refreshes the chat list; leaving it while waiting cancels.
- Channels: ChannelsPage's pulley "Browse channels" → `BrowseChannelsPage` (`teamId`). `ChannelDirectory.search(words, teamId)`: no words → `GET /api/v4/teams/{id}/channels?page=0&per_page=200` (public channels), else `POST /api/v4/teams/{id}/channels/search` `{term}`, 300 ms after the last key, late answers ignored; only type "O" without `delete_at`, sorted by display name. Rows (`ChannelEntryDelegate`) show the purpose and "Joined" from `channelsModel.hasChannel()`. A joined channel opens at once; another → `ChannelActions.join()` (`POST /channels/{id}/members` `{user_id}`) → `opened` → the page replaces itself with ChatPage and the chat list refreshes. Its pull-down menu has "Create channel" → `CreateChannelPage`: name, purpose, Private switch → `ChannelActions.create()` (`POST /api/v4/channels` `{team_id, name, display_name, purpose, type}`); `name` is `ChannelActions::urlName()` (lowercase a-z, 0-9, `-`, `_`; æ ø å ß → ae o a ss, accents dropped, at most 64; fewer than 2 such letters → 26 random ones, as the web app). On success `pageStack.replaceAbove(channelsPage, ChatPage)`; a refusal (name in use) is shown and the fields stay. Leaving: "Leave channel" in a chat's menu on ChannelsPage (`runChatAction` looks at the action's text, as the list of actions varies) and in ChannelInfoPage's push-up menu, both after a Remorse, when `channelsModel.leavable()` (O or P, not `town-square`) → `DELETE /channels/{id}/members/{user}` → `left`: ChannelsPage refreshes and shows "You left …"; ChannelInfoPage goes back to the list (`backToList()`, shared with the conversion). Pages that asked ignore answers they did not ask for and cancel when left while waiting.
- The row is in the header of the chat list. A header that grows does not scroll the list, so ChannelsPage goes to the top when the row appears.

### Categories, favorites and muting

- `GET /users/me/teams/{team}/channels/categories` gives `{categories, order}`: one each of `favorites`, `channels` and `direct_messages`, and the user's `custom` ones. Favorites are just the chats in the favorites category. `PUT` to the same address takes an array and replaces the chats of each category in it, so a move must send both the old and the new category, made from a fresh `GET`. `CategorySync` shows an edit at once, then repeats it on fresh categories, one edit at a time; on failure it goes back to what the server had (`failed`).
- Sections (`Channel::section()`, the `section` role is this key; `sectionTitle()` gives the heading): Drafts, Scheduled messages, Unreads, then the categories in the user's order. Mattermost's Channels category is shown as two sections, Public channels and Private channels, which collapse together. Without categories (old server, no answer) the list is Public, Private, Direct.
- Sorting per category: manual, recent, else by name with muted ones last. Only the section Direct messages is limited to `MaxDirectMessages`.
- A ListView section without rows has no header, so a collapsed category keeps one `placeholder` row of height 0. Unread chats and drafts show anyway, as they are in their own sections. Headers are tapped through `toggleSection()`, which waits for the next event-loop turn. `arrangement` makes the headers ask again whether they are collapsed: ListView reuses them.
- `shownIn` keeps a chat that was just opened in Unreads until `reorder()`.
- Muted = `notify_props.mark_unread` is `mention` in the channel member; its `unreadCount` is then its mentions (`Channel::applyMembership`, so everywhere). `PUT /channels/{id}/members/me/notify_props` keeps the settings it is not given.
- Holding a chat opens an `ActionSheet` (not a ContextMenu: the 10-second refresh may replace the row under it).

### Drafts

- Server API: `GET /users/me/teams/{team}/drafts` (the team's channels and all direct messages), `POST /drafts` (creates or replaces the draft of a channel, or of a thread with `root_id`), `DELETE /users/me/channels/{channel}/drafts[/{root}]`. 501 means the server has `AllowSyncedDrafts` off. A draft without text is deleted by the server, files or not. Mattermost's web and desktop apps use this; Mattermost Mobile does not (its drafts stay on the phone), so it is no reference here.
- `POST` replaces the whole draft, so `Draft::source` sends back what FjordTalk does not show (props, the rest of the priority).
- `DraftSync` (`drafts`): `edit()` stores the text in `settings.conf` (`drafts/<user id>`, only what the server does not have) and pushes it within 3 s, or at once with `flush()`; one request at a time per draft. A server version replaces ours only when it is newer than what we last saved and than our unsynced edit, and never when the question was asked before our last change (`revision`, `asOf`). A deleted draft stays as an empty entry until the next `fetch()`.
- `edit()` only works for the chat given to `open()`, and `setUserId()` forgets that chat: a ChatPage that is still being destroyed after an account switch must not save its text for the new user.
- `DraftKeeper` (in ChatPage) connects it with `ChatInput` and `attachments`: shows the latest draft when the chat opens, saves 1 s after a change, when the page is left and when the app goes to the background, and takes over changes from other devices unless something is unsaved. `writeIn(root)` is for Reply: the thread's own draft comes up, else the text moves there. A sent message deletes its draft through `PostsModel::posted`, also when the user has left the chat.
- As Mattermost's web and desktop apps (`webapp/channels/src/actions/views/drafts.ts`), nothing is synced when the user's preference `advanced_settings`/`sync_drafts` is `false` (404: never changed, so on). Settings → Drafts → Sync drafts (`setSyncing()`) saves that preference (`PUT /users/me/preferences`), so it applies to those apps too, per server; turned off, the drafts on the server are left there, and turned on again they are fetched. `drafts.state` says what happens. Those apps save a draft on the server only when the user leaves the channel or thread or closes the app, and an open text box there does not follow changes from elsewhere until the channel is opened again.
- The Sailfish OS keyboard holds the current word back (preedit): it is not in `TextEdit.text` until it is finished. `ChatInput.commit()` takes it over before sending and leaving; `composing` tells that there is one. Do not commit while the user is writing.
- Live changes come over `TypingWatcher`'s connection (`draft_created`, `draft_updated`, `draft_deleted`; also for our own saves) while a chat is open; the chat list fetches the drafts with each `load()` and 10-second `refresh()`.
- In the chat list a chat with a draft is only in the first section, Drafts (`Channel::DraftCategory`, latest first), with its unread badge and the start of the text as the second line. `reorder()` puts it there when the user comes back from a chat.

### Scheduled messages

- Reference: Mattermost Mobile (`app/actions/remote/scheduled_post.ts`, `app/screens/scheduled_post_options`). As there, they are on when the client config has `ScheduledPosts` `true` and the license has `IsLicensed` `true` (Mattermost 10.3+). `serverFeatures.scheduledMessages` hides the menu item otherwise. `ServerFeatures` asks once per account, and again only when there was no answer; add new features that depend on the client config there.
- Server API: `POST /posts/schedule` (`scheduled_at` in ms), `DELETE /posts/schedule/{id}`, `GET /posts/scheduled/team/{team}?includeDirectChannels=true` (an object with the lists `<team id>` and `directChannels`).
- `ScheduledPosts` fetches the list with each `load()` and 10-second `refresh()` of the chat list; the WebSocket events are not used. A removed message disappears at once, and the list is fetched again after the answer, so it comes back when it could not be deleted. An answer asked for before a change is thrown away (`m_edits`).
- `sending` is still true while `scheduled` is emitted, so `DraftKeeper` does not take the text for a new draft; `accepted`, emitted just before it, deletes the draft (`DraftSync::discard`). They are two signals because QML handlers of a signal run before connections made in C++: with one, the page would show the draft again before it is deleted. `PostsModel` likewise emits `posted` before `sent`. When it fails, the text and files stay in the chat.
- In the chat list each message is a row of its own (`scheduledId` role) in the section `scheduled`, soonest first, and its chat is still in its usual place. So the same channel id can be in several rows: look chats up with `rowOf()`, which skips these. The section is hidden while searching and cannot be collapsed.
- Messages cannot be edited, moved to another time or sent at once from FjordTalk.

### Freezes

- `FreezeWatcher` (its own thread) asks the main thread for a sign of life every 10 s. Without one it writes the main thread's call stack to stderr and to `~/.config/io.github.fsilye/harbour-fjordtalk/freeze.log`, once per freeze: only function and library names. A freeze without an entry there means that the main thread was running, so look at the page (an overlay, a menu, the page stack) instead.
- The cause of the freezes reported for 0.23 is not confirmed; ask for `freeze.log`.
- Never bind the width of a wrapping `StyledText` label to its `implicitWidth`: with inline pictures (emoji) that is a binding loop. Give it a fixed width and use `contentWidth`, as in `ChatBubble`.
- `Markdown` runs on the main thread. Regular expressions that look for a closing mark take time by the square of the length, hence `MaxEmphasisLength`.

### Message priority

- On when the client config has `PostPriority` `true` (`serverFeatures.messagePriority`), as in Mattermost Mobile. Only for a channel's own messages: the server takes none in threads, so ChatPage's `priority` is empty while replying.
- A post has it in `metadata.priority`, a draft and a scheduled message in `priority`; always the object `{ priority, requested_ack, persistent_notifications }` with all three, or the server cannot send the scheduled message. Use `PostPriority` for both.
- The chosen priority is `DraftKeeper.priority`: saved with the draft and gone once the message is sent (`Draft::clear()`). Without a text there is no draft, so a priority alone is forgotten when the chat is left.
- Requests for acknowledgement and persistent notifications are not supported: those in a draft from another app stay in the draft, but a message sent from FjordTalk has none.

### Live messages

- `TypingWatcher::postEvent` (`posted`, `post_edited`, `post_deleted`; the post is JSON in a string, and a deleted one may have `delete_at` 0) → `PostsModel::takeEvent()`. Our own messages come this way too, before or after the answer to `send()`: always look for the id before adding. Reactions by others are not live; they come with the next `catchUp()`.
- `catchUp()` asks `?since=` for everything new, changed or deleted (deleted ones have `delete_at`) and runs on every `connected()` and when the app comes to the front. `m_completeTo` is only moved by a whole answer, never by a single message. 1000 posts is the server's limit, then the chat is loaded again; during a `load()` it waits (`m_outdated`). An `excerpt` gets no new messages.
- The connection itself is `EventStream`, shared with the notifications. `beat()` (every 30 s) drops a connection that has not answered the last ping, or never opened; `wake()` connects anew when the app comes to the front.
- ChatPage: `following` (at the bottom, set when a movement ends) scrolls new messages in; otherwise the ListView keeps its place and `newBelow` shows the button. `arrived` → `markSeen()` calls `channelsModel.markViewed()` once per batch, only while the chat is on screen and the app in front.

### Notifications

- Only while the app runs (also minimised): Mattermost's push goes through Apple and Google. Each logged-in server has an `AccountAlerts` with an `EventStream` and an `ApiClient` of its own, so it can be deleted with its answers under way. Turned off in Settings there are none. The wait after a failed connection doubles up to 5 minutes.
- `posted` events carry `mentions` (a JSON string with user ids; the server knows keywords, groups and ignored @all), `channel_type`, `channel_display_name` and `sender_name`. `Alert::findKind()` only finds out which switch in Settings it belongs to (`core/Mentions`, shared with the cover).
- Before a notification the server is asked for `/channels/{id}/members/me` (muted: `mark_unread` is `mention`; `push` is `none`; `last_viewed_at`) and `/users/me/status` (`dnd`, `ooo`). Nothing of that is cached. As in Mattermost, a muted chat gives none at all, not even for a mention.
- Read elsewhere: `multiple_channels_viewed` (`channel_times`), `channel_viewed` (older servers), `thread_read_changed`. Servers can have these turned off (`EnableChannelViewedMessages`), so `check()` also compares `last_viewed_at` while a notification is up.
- `catchUp()` after every connection: chats with `last_post_at` after `m_completeTo` and a mention → `posts?since=`. The first run only sets `m_completeTo`, from the server's own times, never the phone's clock. `m_handled` has the messages already decided about, wanted or not.
- `check()` runs every 5 minutes (`StatusCheck`, also while the phone sleeps) and when the app comes to the front. It keeps a connection that answers (`EventStream::probe()`): the server sets the user online with every new one, and away after 5 minutes.
- `SystemNotifications` (Nemo.Notifications; Sailjail's Base permission allows it) shows one per chat. Tapping calls `openMessage` over D-Bus (`UrlHandler`) → `Notifications::open()` → `app.openMessage()`. It may be what started the app: `pendingAccountId` waits for `restoreSession()`. An empty `previewSummary` counts as "not set" until it has had a value, so only a notification that is up can change without a banner.
- `ChatPage.shownChannelId` → `notifications.shownChannelId`: the chat on screen gets none, and opening a chat takes its notification away.

### Typing

- Typing exists only on Mattermost's WebSocket. `TypingWatcher` opens it (`wss://<server>/api/v4/websocket`, `Authorization: Bearer`) only while a chat is open: ChatPage calls `watch(channelId)` and `leave(ticket)` (which does nothing when another chat is watched by then: with a rebuilt page stack the new ChatPage exists before the old one is destroyed); a dropped connection is retried after 5 s while watching. It shows others for 6 s after their `typing` event (channel in `broadcast.channel_id`) or until their `posted`; `sendTyping()` sends `user_typing` at most every 3 s (ChatInput's `typed()`).
- Never use a `QSslSocket` on the main thread (0.26 froze at every start; `freeze.log` showed `QBasicMutex::lockInternal` in QtNetwork). Qt 5.6's `startHandshake()` holds one lock for the whole app during `SSL_connect`. For a network request that runs in Qt's HTTP thread and, through the PSK callback, waits for the main thread (`BlockingQueuedConnection`); a handshake on the main thread then waits for the lock. `EventStream` therefore has its `WebSocketClient`s in a thread of their own, talks to them only with queued signals, and the main thread never waits for that thread. Newer Qt has no such lock, so tests on a PC do not show it.
- WebSocket rules (learned from the crashing first 0.7.5): never `std::random_device` directly (`randomBytes()` from `core/RandomBytes`), never abort a QSslSocket inside its own signal (`WebSocketClient::fail` defers it), disconnect sockets in destructors.

### Chat list search and About me

- ChannelsPage has a `SearchBar` (transparent background, text field, search button, clear button) in the list header under the PageHeader, so the pulley menu is above it. A ListView header is created once and survives model resets, so filtering keeps the keyboard (the earlier emoji-picker problem came from a GridView header). Silica's plain `SearchField` was too easy to miss. It sets `channelsModel.filter`: `ChannelsModel` keeps every chat of the team in `m_all` (all direct messages named) and shows either the usual list (`limitDirect`) or every chat whose display name (or, for channels, name) contains the filter (`visibleChats()`); `refresh()` and `markViewed()` work on both.
- About me (pulley menu of TeamsPage and of ChannelsPage) shows `myProfile.details` (`/users/me`) and the status from `/users/me/status`. Picking Online, Away, Do Not Disturb or Offline calls `setStatus()`: shown at once, then `PUT /users/{id}/status` (`ApiClient::put`) - the server sets it manually and pushes it to every device of the user; a refusal puts the old status back. While the page is open the status is fetched every 15 s (`refreshStatus()`, skipped while a change is under way).
- Custom status (About me, a ComboBox: the presets, Custom... → `CustomStatusDialog` with own text and an emoji from the emoji picker → `setCustom()`, Clear status; the menu is put back to what is set after each change, `menuSync`): `customStatus` reads `props.customStatus` of `/users/me` (expired ones count as none) and sets the presets In office (`office`), Home Office (`house_with_garden`), Out sick (`face_with_thermometer`) and Vacation (`beach_with_umbrella`) with `PUT /users/me/status/custom` (no duration: it stays), or clears it (`DELETE`).

### Status from Nextcloud

- Nextcloud is the only source of automatic statuses. The status by location (0.10.3 - 0.12.1) was removed; `AppSettings` deletes the places it had saved.
- Settings → Nextcloud → Status from Nextcloud (`AppSettings::nextcloudStatus`, off by default). Without a login the switch opens `NextcloudLoginPage`, and SettingsPage turns the option on when the login is done (`optionAfterLogin`); logging out turns it off, and turning it off takes back what it set (`followNextcloud` in `main.cpp`).
- Login: Nextcloud's Login Flow v2, as its own apps use, `https` only. The user gives only the address. `POST /index.php/login/v2` → a login page for the web browser (`browserRequested`; any login the server offers, SSO included) and a poll token; `POST /index.php/login/v2/poll` every 2 s answers 404 until the user is done (at most 20 minutes), then once with `loginName` and a token for FjordTalk (`appPassword`, sent as Basic authorization; the user never sees it). The user id for the paths comes from `/ocs/v2.php/cloud/user`: it can differ from the login name. Logging out deletes the token (`DELETE /ocs/v2.php/core/apppassword`); a 401 later ends the login (`reject()`). OAuth2 (0.11) was dropped: it needs a client ID and secret from the server's administrator.
- A `StatusCheck` calls `nextcloudStatus.check()` every 5 minutes; `finished()` must always follow. Nextcloud is asked every `FetchMinutes` (15): the working hours are the CalDAV property `calendar-availability` of `/remote.php/dav/calendars/<user>/inbox/` (there is no OCS call for them), the absence is `/ocs/v2.php/apps/dav/api/v1/outOfOffice/<user>/now` (404: none).
- `ServerStatuses` sets the status on every logged-in Mattermost server; each server saves it and sends `status_change` / `user_updated` to all the user's apps. The active server's custom status goes through the shared `customStatus`, the others through `AccountClients`. `finished()` is emitted only when all servers have answered (`settled`), as the phone may sleep after it. An answer without the new status counts as a failure (`AutoAway`) and is tried again at the next check; `serverStatuses.errorText` is shown in Settings.
- Mattermost's web and desktop app can turn an Away back to Online when they start (the user's `auto_reset_manual_status` preference). That looks like a choice by the user, so it stays.
- Rules, per server: outside working hours or absent, Online becomes Away once per period (`awayPeriod`), so a status picked afterwards stays; back at work only an Away set here (`awaySet`) becomes Online. Do Not Disturb and Offline are never changed. Absent also sets the custom status Vacation, once per absence (`CustomStatus::applyAbsence`), never over Out sick or an own text; it is cleared when the absence ends. No working hours in Nextcloud: nothing is changed.

### In a meeting from the Nextcloud calendar

- Settings → Nextcloud → In a meeting from Nextcloud calendar (`AppSettings::meetingStatus`, off by default), with the same login. The calendars (`PROPFIND` depth 1 on the calendar home) are listed below it with a switch each; none is chosen at first, and the choice (folder names) is kept on the phone and forgotten on logout. The header `X-NC-CalDAV-Webcal-Caching: On` makes Nextcloud serve calendars subscribed to by link like its own.
- Every 5 minutes (`StatusCheck`) `MeetingStatus` sends each chosen calendar a `calendar-query` `REPORT` for the minute from now on; `expand` lets the server work out repeating events and time zones. `CalendarEvents::meetings` leaves out all-day, cancelled and free (`TRANSP:TRANSPARENT`) events and invitations the user declined (their addresses: `calendar-user-address-set`). Of an event only start and end are used: never show or save its title or participants.
- `CustomStatus::applyMeeting` sets In a meeting (`calendar`) with `expires_at` = the latest end, so Mattermost hides it even when FjordTalk is not running. It only replaces no status, In office or Home Office, once per meeting, and puts that preset back afterwards (`meetingStatus/<user>/until`, `/before`). When a calendar does not answer, a meeting under way is kept. Settings always says why there is no In a meeting: `meetingStatus.state`, `customStatus.meetingBlocked` and the errors.

### Share files from Nextcloud

- Settings → Nextcloud → Share files from Nextcloud (`AppSettings::nextcloudFiles`), with the same login. It is kept per Mattermost account (`nextcloudFiles/<account id>`, `setActiveServer()` on `accountChanged`), off by default; logging out of Nextcloud turns it off on all of them.
- ChatPage's `PushUpMenu` → "Share from Nextcloud" → `NextcloudFilesPage` → `NextcloudSharePage` → `linkCreated(url, name)` → `ChatInput.addLink()`. Nothing is sent by itself: the link waits in the text box, as Markdown or as a link in the rich text editor.
- Browsing is WebDAV (OCS cannot list files): `PROPFIND` depth 1 on `/remote.php/dav/files/<user>/<path>`. `oc:permissions` with `R` means the user may share it. The list changes only when the next folder has been read.
- The link: `POST /ocs/v2.php/apps/files_sharing/api/v1/shares` with `shareType=3` and `permissions=1` (read only, always). An empty `expireDate` means never; without the field the server sets its usual date. `/ocs/v2.php/cloud/capabilities` (`files_sharing.public`) tells whether links are allowed, whether a password is required and the longest expiry (`ShareRules`). Refusals show the server's own message (`ocsProblem()`), e.g. its password rules.
- Each link is a new one, so its password and expiry apply to it alone. A link made after the user left the page is deleted again. The password is never put into the message or saved.

### Channel members

- ChannelInfoPage is a `SilicaListView`: the details are its header, and for channels and group messages the rows are `channelMembers` (`/channels/{id}/members`, 200 per page up to 2000, then `POST /users/ids`), shown with `MemberDelegate` in the sections Administrators (`scheme_admin` or the `channel_admin` role) and Members. Direct messages show no member list.
- Group messages ("G", a direct chat with more than two people) also show Shared files in the list footer, after the members (the newest 5, then 10 more per "Show more"; `filesShown`): `ChannelFilesModel` collects `metadata.files` from the chat's posts (200 per page, at most 5 pages, at most 100 files, newest first). `FileIcon` (in `FileDelegate` and `PostAttachment`) picks a theme icon from `PostFile::kind()` (extension first, then MIME type: image, video, audio, pdf, text for Markdown/plain text, document, spreadsheet, presentation, archive, rpm, apk, other). Tapping a file calls `ChatPage.showMessage(postId, postAt)` and goes back to the chat.
- A group message's info page has a PushUpMenu with "Convert to private channel" → `ConvertToChannelDialog` (name, team from `teamsModel`) → `POST /channels/{id}/convert_to_channel` (Mattermost 9.1+) with `channelNameFor()`'s URL name. On `converted` the stack goes back to the chat list (`objectName: "channelsPage"`), which loads again.

### Cover

- `CoverPage` shows the logo as a faint background and up to four pages, each switched in Settings → Cover (`AppSettings::coverUnreads`, `coverMentions`, `coverEveryone`, `coverKeywords`, all on by default): the unread messages of all servers (`unifiedUnreads.unreadMessages`, taken only when the model is not busy, as it empties while reloading), the latest mention of the user (`latestMention`) the latest @all, @here or @channel (`latestAllMention`) and the latest message with one of the user's keywords (`latestKeywordMention`). The cover actions: `icon-cover-message` opens what the page shows, `icon-cover-next` goes to the next page (only with more than one page). Without pages, or logged out, it shows the app name and server.
- While on Home (`Cover.Active`) the cover reloads at once and every 2 minutes. Tapping the cover itself only brings the app to the front, on the page the user left. Never navigate or rebuild the stack because the app became active: coming back from another app looks the same, and it would destroy the `ChatPage` that waits for a photo (`CameraLauncher`). The open action (`openShownPage()`) emits `activationRequested` → `app.activate()` and then opens the page, if it has something: `unreadsRequested` → `app.showUnreadsFromCover()` (the cover is an inline Component in `harbour-fjordtalk.qml`, so it never needs the `app` id) or `requestOpen()` → `openRequested` → `app.openMessage()`. Both rebuild the stack (homeTimer, `pendingUnreads`/`pendingChat`) on the right server, with Unified Unreads or the chat on top.
- `LatestMention` asks every logged-in account (`AccountClients`). The user: `POST /teams/{id}/posts/search` with `@username`. Keywords: the user's `notify_props.mention_keys` from `/users/me` (without the username), searched as an "or" search, phrases quoted. @all, @here and @channel cannot be searched ("all" and "here" are full-text stop words), so the latest `ScanPosts` messages of the `ScanChannels` most recently active chats of each team are read instead. Every hit is checked with a regular expression for the mention itself (case-insensitive, a word of its own), which becomes `match` (shown in the cover title); own and system messages are skipped. The newest is named with `/users/{id}` and `/channels/{id}`; the last result stays until a newer one is found or the account changes (`clear()`).
- `ChatPage` takes `focusPostId` and `focusAt`: `PostsModel::load(channelId, focusPostId, focusAt)` loads the latest page and, when the message is not in it, every message since it (`?since=`). The server sends at most 1000 of those, so a message still missing is loaded by itself with 60 before and 60 after it; `excerpt` then shows a button to the latest messages, and sending loads them. `focusFound(row)` centres the message, which stays highlighted for a moment (`flashPostId`).

### Reactions and replies

- The message menu (ActionSheet in ChatPage, `messageActions()` gives the actions' names; keep them plain strings set before the sheet opens) has, in this order: React with emoji, Reply, Read messages threaded (both not inside a thread; the latter for a message with replies and for a reply), for own messages Edit and Delete, for others' Mark as unread (as in Mattermost Mobile), Save to Downloads (when it has files that are not saved yet), Save message / Remove from saved messages, Copy text (the `message` role, the Markdown as written) and Copy link to message (`PostsModel::permalink`: `<server>/_redirect/pl/<postId>`, which Mattermost redirects to the right team). Copies go to `Clipboard.text`, confirmed with `Notices.show`.
- Reactions come with each post in `metadata.reactions`; `PostsModel`'s `reactions` role groups them per emoji `{ name, count, own, imageUrl }` in the order first used. `ChatBubble` lays `ReactionBadge`s over its top right corner (`y: -height / 2`, `Qt.RightToLeft`); `reactionOverlap` tells `PostDelegate` how much room to leave above.
- `addReaction` / `toggleReaction` change the list at once and then `POST /api/v4/reactions` or `DELETE /api/v4/users/{me}/posts/{post}/reactions/{emoji_name}` (`ApiClient::deleteResource`); a refusal undoes the change. Reactions use emoji short names (`EmojiModel::nameAt`, the picker's `picked(text, name)`).
- Tapping a message opens an `ActionSheet` (a panel over the page; it scrolls when the actions do not fit; only `shown` is animated, never `y`, because its height changes with the actions while it opens). Do not use a ListItem `ContextMenu` in ChatPage: it did not open in the bottom-to-top message list. A reply sends `root_id` = the thread's first post (the post's own `root_id`, or its id). The `replyTo` role gives "author: snippet" of the answered post when it is loaded.

### Edit, delete, unread and saved messages

- Edit: `PUT /posts/{id}/patch` with only `message` (without `file_ids` the files stay). `EditMessagePage` keeps the text until the server has accepted it, and is apart from `ChatInput` so the chat's draft is not touched. `Post::message` is `message_source` when the server sends it. Delete: `DELETE /posts/{id}` after a `Remorse` popup; the server deletes a thread's replies with its first message, so `removeRows()` does too and the popup says so (`hasReplies`).
- FjordTalk does not read the user's permissions: Edit and Delete are offered for own messages, and the server's refusal (permission, time limit for editing) is shown. Administrators cannot change others' messages here.
- Mark as unread: `POST /users/me/posts/{id}/set_unread` with `collapsed_threads_supported: false`, as replies are shown in the chat and counted with `msg_count`. `markedUnread` → `ChannelsModel::refreshAgain()`, which drops a refresh under way. ChatPage's `keptUnread` then keeps live messages from marking the chat as read while it stays open.
- Saved = a preference `{category: "flagged_post", name: <post id>, value: "true"}`: `GET /users/me/preferences/flagged_post` (404: none), `PUT /users/me/preferences`, `POST /users/me/preferences/delete` (arrays). `SavedPosts` shows a change at once, sends one request at a time per message and takes it back on failure; ChatPage calls `refresh()` when it opens. Bindings use `savedPosts.revision`.
- `SavedMessagesPage` lists `GET /users/me/posts/flagged` (pages of 200 until an empty one, at most 5). While the page exists the list follows what is done in a chat opened from it (`followMessageActions` in `main.cpp`); `m_removed` keeps a message away that an older answer still has.
- `actionFailed`, `markedUnread` and `savedPosts.failed` are shown by `harbour-fjordtalk.qml`, as the user may have left the chat.

### Emoji

- Mattermost's emoji set: data in `emoji/emoji.json` (built by `tools/build-emoji-data.py` from Mattermost Mobile's `app/utils/emoji/emoji.json`, skin-tone variants left out); pictures from the active server at `/static/emoji/<image>.png` (the same address Mattermost's webapp uses, `getSystemEmojiImageUrl`). Never bundle emoji pictures.
- `EmojiData` (core, one shared instance, loaded in `main.cpp`, server set on `accountChanged`) turns `:short_names:` and Unicode emoji into `<img>` tags; `Markdown::plain` applies it before emphasis (short names contain underscores).
- `EmojiCache` copies every emoji picture to `<cache>/emoji/<image>.png` (4 downloads at a time, started on `accountChanged`, only the missing ones) and marks them in `EmojiData`; `EmojiData::imageUrl` then returns the local `file://` URL, so emoji work offline. A QNetworkDiskCache alone is not enough: QNetworkAccessManager refuses requests while offline unless they are `AlwaysCache`, and it only holds pictures already seen.
- Other pictures loaded by QML go through `AuthorizedNetworkFactory`, whose managers have a `QNetworkDiskCache` (100 MB, one folder per thread under the app's cache location).
- In `EmojiPickerPage` the search field sits above the grid, never in its `header`: the grid is rebuilt as the user types and a field inside it loses focus (and the keyboard). The filter is applied after a 250 ms pause.
- `EmojiModel` (`emojiModel`) drives `EmojiPickerPage`: category, search `filter`, frequently used (counts in `settings.conf` under `emoji/usage`). `pick()` returns the Unicode characters (or `:name:` for Mattermost's own) to insert. ChatInput's emoji button → `emojiRequested` → the picker → `insertText()` at the remembered cursor, and back to the chat.

### Media files

- ChatPage's `PushUpMenu` → "Send media" → `MultiContentPickerDialog`, or "Send file" → `MultiFilePickerDialog` (any type, in the folders the app may read; both Sailfish.Pickers) → `attachments.add(urls)`. Nothing is sent by itself: `AttachmentQueue` (`attachments`) uploads each file at once (one at a time) and `AttachmentStrip` shows them above the text box; Send calls `postsModel.send(text, attachments.fileIds())`, then `attachments.clear()`. At most `AttachmentQueue::MaxFiles` (10), and none larger than `MaxFileSize` in the server's client config (fetched once per server by `reset()`; unknown: the server refuses it).
- "Take a photo or video" → `CameraLauncher::openCamera` (`cameraLauncher`): ProCam if `/usr/share/applications/procam.desktop` exists (D-Bus `com.procam.camera`, `/`, `com.procam.camera.ui.showViewfinder`), else the Sailfish OS camera (`com.jolla.camera`). Sailjail's Base policy may refuse calling another app's D-Bus service; then the camera's `.desktop` file is opened with `QDesktopServices::openUrl` (the file opener, allowed for every app). Not verified on a device yet.
- The cameras do not hand photos back. `CameraLauncher` watches `~/Pictures|Videos/{ProCam,Camera}` (QFileSystemWatcher) from `openCamera()`; when FjordTalk is in front and the files saved since then have been unchanged for 1.5 s (ProCam processes photos after the shot; videos are moved out of `.recording` when done), it emits `capturesFound(paths)`. ChatPage adds them to `attachments` and calls `stopWaiting()` when it closes; waiting ends after `WaitMinutes` (15). ProCam's custom or memory-card folders are not watched.
- `ApiClient::uploadFile` sends one file as multipart to `POST /api/v4/files` (with `channel_id`, 10-minute timeout). It sets its own boundary of letters and digits: Qt's default one has '/' and '=', which Mattermost's Go parser rejects in an unquoted Content-Type header.
- Received files come from `metadata.files` (or `file_ids`); the `files` role gives `width`/`height` (0 when unknown) and the `thumbnail` (`/api/v4/files/{id}/thumbnail`, about 120 px: only for small things such as `AttachmentStrip`), `preview` (`…/preview`, up to 1920 px wide) and `original` (`/api/v4/files/{id}`) addresses, loaded through `AuthorizedNetworkFactory`.
- `PostAttachment` shows a picture from its `preview`, decoded at the size it is shown (`sourceSize.width`), so it is sharp without using much memory; if that fails it tries the `thumbnail`, then shows the file's icon. It is never wider than the picture itself (but at least `itemSizeExtraLarge`), and tall pictures are made narrower so they are at most 1.25 × as tall as the widest picture. A tap on the picture → `pictureClicked` → `ImageViewerPage` (ChatPage); held → the message menu, as a tap on the message.
- `ImageViewerPage` shows the preview at once and the `original` on top when it has been loaded (at most 4096 px on its longest side, `autoTransform` for EXIF rotation). Pinch or tap twice to zoom (1 = fitted to the screen, at most 4×) around the fingers; a single tap (after 300 ms) shows or hides the name. The pull-down menu (only when not zoomed) saves to Downloads through `fileDownloads` or opens the saved file.
- Saving: tapping a file → `ChatPage.useFile` → `FileDownloads` (`fileDownloads`; `states` by file id) → one `FileDownload` per file, which streams `GET /api/v4/files/{id}` to a hidden `.fjordtalk-*.part` in `~/Downloads` and renames it when all of it is there. Only status 200 is the file (redirects are not followed, the token stays with the server); it is given up after 60 s without a byte. Pictures take no taps (these open the message menu, which has "Save to Downloads").
- File names come from the sender: always go through `DownloadName::safe` and `freePath`; nothing is ever replaced.
- Opening: `QDesktopServices::openUrl`. `.desktop` files are never opened, as that would start the program they name; packages (.rpm, .apk) only after `OpenPackageDialog`. Whether Sailfish OS' installer opens an .rpm from the sandbox is not verified on a device yet.

### Reading documents

- `PostFile::viewer()` says how the app shows a file: "pdf" (`PdfPage`), "markdown" (`MarkdownPage`) or not at all. `ChatPage.useFile` pushes the page, which calls `documentView.open(...)` and, when it is destroyed, `close(ticket)`. The document goes to the cache folder (`documents/`), never to Downloads, and is removed when the page closes and at startup. At most 50 MB (PDF) or 2 MB (Markdown).
- PDF: a Sailfish WebView with Mozilla's PDF.js (Apache-2.0, `pdf/`, unchanged; see `pdf/README.md`). Not Poppler, which is GPL, and not Sailfish.Office, which is not a public API. A `file://` page may not load other local files, so `PdfPageWriter` puts viewer, PDF.js and document into one HTML file; do not relax the WebView's security preferences instead. The WebView is Gecko 91 or newer: no newer JavaScript in `viewer.html`. Keep `isEvalSupported: false` (CVE-2024-4367) and the Content-Security-Policy: the document comes from someone else. Only the pages near the screen are drawn.
- Markdown: `MarkdownDocument` → `blocks` → `DocumentBlock` in a list view. Pictures are shown as links, so nothing is loaded from the network; only web links can be tapped.
- The WebView takes sideways swipes, so every document page needs `DocumentHeader` with its X.

### Profile pictures

`GET /api/v4/users/{id}/image` needs the session token, which QML `Image` cannot send, so `main.cpp` installs `AuthorizedNetworkFactory` on the QML engine. Only users whose `last_picture_update` is > 0 have uploaded a picture; for the rest `UserDirectory::avatarUrl` is empty and nothing is shown (no generated default). The `?_=<last_picture_update>` query makes a new picture a new address. Show pictures with the `Avatar` component.

### Chat

`GET /api/v4/channels/{channel_id}/posts?page=0&per_page=60` returns `{order, posts}`; `order` is newest first, which is also the model order, so `ChatPage` uses `verticalLayoutDirection: ListView.BottomToTop`. Messages are chat bubbles (`PostDelegate` → `ChatBubble`): own on the right in `Theme.highlightBackgroundColor`, others on the left in a faint `Theme.primaryColor`, so they work in dark and light ambiences - never hard-code colors. `PostsModel` gives `dayStart`, `groupStart` and `groupEnd` (same user, same day, ≤ `GroupGapMinutes` apart); `insert()` re-signals the neighbours because their groups may change. Sending: `POST /api/v4/posts` with `{channel_id, message}`; the returned post is added, unless the live connection was faster. Messages are stored as Markdown and shown through `Markdown::toStyledText` (`Label { textFormat: Text.StyledText }`) – keep that converter small and chat-oriented, and always HTML-escape before adding tags. New messages come live, see Live messages.

### Threads and older messages

- Reference: Mattermost Mobile (`app/actions/remote/post.ts`: `fetchPostThread`, `fetchPostsBefore`). Replies are shown in the chat as well, so `set_unread` and the counts stay those without collapsed threads.
- The thread page is `ChatPage` itself, pushed on top of the chat with `threadId` (the thread's first message) and `chat` (the page below). It uses `threadPosts` and `threadAttachments` instead of `postsModel` and `attachments`: in ChatPage always go through `posts` and `uploads`, and in `main.cpp` through `Backend::allPosts()`, so that both models hear of everything.
- `GET /posts/{id}/thread` returns the whole thread; its `order` is not to be trusted, so `Post::threadFromJson()` sorts. `catchUp()` of a thread fetches it again and removes what is missing; 404 means that the thread is deleted.
- The live connection belongs to the chat below: the thread page never calls `watch()` or `leave()`. When the thread closes, `backFromThread()` makes the chat catch up.
- `DraftKeeper.threadId`: the thread page keeps the thread's own draft. `leaveThread(root)` hands a reply begun in the chat over to it.
- `replyCount` is the server's `reply_count`, which is 0 for every message unless the request says `skipFetchThreads=true` (seen in the server's `getRootPosts` and `GetPostsSince`); all requests for a chat's messages do. It is changed by `countReply()` when a reply comes or goes.
- Older messages: `GET /channels/{id}/posts?before=<oldest id>&per_page=60` when less than two screens are left above (`listView.nearOldest`), until a page is not full (`hasOlder`). `olderTimer` waits a moment after each page: the list does not know its new height at once and would ask again.

---

## 1. Single Responsibility & Function Granularity

Write small, deterministic functions that perform exactly one task.

- One purpose per unit: A function must either transform data, query state, or trigger an action—never all three simultaneously.
- Function size: Keep C++ functions under 25 lines and QML/JS functions under 15 lines. If a function requires branching across multiple logical stages, decompose it into private helpers.
- C++ Purity: Prefer pure free functions (in anonymous namespaces or dedicated utility namespaces) or const member methods over state-mutating routines. Avoid hidden side effects.
- Declarative first in QML: Do not use JavaScript functions in QML for behavior that can be expressed declaratively with state bindings, Binding, or property expressions.

---

## 2. Reuse & Dependency Discipline

Never re-implement existing logic. Search the repository before adding new helpers or algorithms.

- Check core utilities first: Review existing utility modules, shared helpers, and base models before writing new logic.
- Leverage Qt APIs: Prefer standard Qt primitives (QStringView, QDir, QUrl, QRegularExpression, QtConcurrent) and standard library algorithms (<algorithm>) over custom parsing or filtering loops. (QStringView is not in Qt 5.6 – see section 0.)
- DRY enforcement: If identical logic appears in two places, extract it into a shared utility class/function or a reusable QML component immediately.
- Minimal coupling: New helpers must accept the narrowest required type (e.g., pass QStringView or const QUrl& rather than entire configuration objects).

---

## 3. Code Style & Conventions

Follow official Qt and QML style guides consistently across the entire project.

### C++ Standards

- Naming:
  - Classes and Structs: PascalCase
  - Functions and Methods: camelCase
  - Member variables: m_camelCase
  - Constants and Enums: PascalCase or kCamelCase
- Modern C++: Target standard C++ (C++17/C++20). Prefer auto only when the concrete type is explicitly repeated on the right side of the assignment.
- Memory & Object Trees:
  - Strictly use QObject parent-child hierarchy for ownership where applicable.
  - Use smart pointers (std::unique_ptr, QPointer, QSharedPointer) when QObject ownership is insufficient. Never leave raw owning pointers.
- Signals & Slots: Use the modern compile-time syntax exclusively (connect(sender, &Sender::signal, receiver, &Receiver::slot)). String-based SIGNAL() and SLOT() macros are forbidden.

### QML Standards

- Property Order: Maintain uniform declaration order within every QML element:
   1. id
   2. Property declarations (property int count)
   3. Signal declarations
   4. JavaScript functions
   5. Object properties (x, y, width, height)
   6. Visual layout anchors (anchors.\*)
   7. Appearance properties (color, opacity, visible)
   8. Signal handlers (onClicked, onTextChanged)
   9. Child items / Components
  10. States and transitions
- Property Bindings: Avoid breaking declarative bindings with imperative JavaScript assignments (e.g., avoid width = parent.width inside an imperative handler).
- Handlers: Avoid inline heavy JavaScript inside event handlers (onClicked: { ... }). Delegate non-trivial logic to dedicated C++ backend slots or well-scoped helper functions.

---

## 4. QML Component Library Development & Maintenance

Shared UI elements must live in the designated design system / component library module (`qml/components/`).

- Atomic Design: Keep reusable UI controls (AppButton, AppTextInput, AppDialog) decoupled from application domain state and network models.
- Strict Encapsulation:
  - Never reference outer parent IDs or global singleton models directly inside library components (in FjordTalk: no `session`, `teamsModel` or `appVersion` inside `qml/components/`).
  - Expose external behavior exclusively via explicit property, signal, and alias declarations.
- Documentation: Every reusable component must contain a brief QDoc/header comment explaining its properties, signals, and an example usage snippet.
- Preview & Isolation: Ensure shared components can instantiate independently inside a dummy test harness or qmlscene without crashing due to missing backend dependencies.

---

## 5. Living Documentation & Continuous Alignment

This document is a living contract. Keeping it accurate is part of the implementation definition of done.

- Synchronized updates: When refactoring directory layouts, changing project dependencies, deprecating utilities, or establishing new UI patterns, update this file in the exact same commit or pull request.
- Agent Verification Step: Before concluding any task, verify:
  1. Did I introduce any duplicate logic?
  2. Are all new QML components properly isolated and placed in the component library?
  3. Does the implementation violate any convention stated in this file?
