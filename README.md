# FjordTalk
A Sailfish OS client for Mattermost servers.

This project aims to make a client based on the source code for Mattermost Mobile. It is not based on [harbour-mattermost](https://gitlab.com/sashikknox/harbour-mattermost), as it was released under a not compatible license.

I hope this project shows my passion for Mattermost and Sailfish OS, and truly hope that I will be able to combine this two projects in to a beautiful app that I can use at work and at home. As I am not a coder, this app is developed with Claude (AI).

## Features (0.45)

- Log in with email/username and password, as the server allows (including AD/LDAP).
- Multi-factor authentication: the app asks for the authenticator code when the server requires it.
- Single sign-on (OAuth 2.0 / SAML): GitLab, Google, Entra ID (Office 365), OpenID Connect and SAML, using the same PKCE code exchange as Mattermost Mobile. The buttons, and whether SSO opens in the Sailfish OS web browser or inside the app, come from the server's settings.
- Follows the system text size (Normal, Large, Huge, Gigantic).
- After logging in: a list of all teams you belong to. Tap a team to see the channels you are a member of and your 10 most recent direct messages, grouped into Drafts, Scheduled messages, Unreads, Favorites, your own categories, Public channels, Private channels and Direct messages, with the number of unread messages.
- Swipe left in a chat for information about the channel or the person you are chatting with.
- New message (pulley menu of the chat list): search for anyone on the server, choose one person for a direct message or up to seven for a group message, and start the chat. If you already have a chat with the same people, that one opens.
- Channels: "Browse channels" (pulley menu of the chat list) lists the team's public channels with their purpose; search them, tap one to join it and read it. Its pulley menu creates a public or private channel. A chat's menu (hold it in the chat list) and the push-up menu of channel info leave a channel; the team's default channel (Town Square) cannot be left.
- Profile pictures next to the names of users who have uploaded one.
- Attach pictures, videos and any other file, such as an .rpm package, with Attach in the tool row below the text box in a chat (Sailfish OS' own pickers), or take a photo or video with Camera (ProCam when installed, else the Sailfish OS camera); they wait as thumbnails above the text box and go out with your text when you press Send.
- Pictures in a chat are sharp: they are loaded from the server's preview at the size they are shown. Tap one to see it on the whole screen, pinch or tap twice to zoom, and pull down to save it to Downloads.
- Read PDF and Markdown documents from a chat in the app: tap one to open it, scroll, and close it with the X in the top right corner. Nothing is loaded from the network but the document itself.
- Save files from a chat: tap a file to save it to Downloads, and tap it again to open it. For packages (.rpm, .apk) FjordTalk first reminds you to only install what comes from someone you trust. Pictures, PDF and Markdown documents are saved from the message's menu.
- The cover on Home shows the unread messages of all your servers, the latest message that mentions you, the latest @all, @here or @channel and the latest message with one of your keywords; the arrow goes to the next page, and the message button opens what it shows. Tapping the cover itself takes you back to where you were. Each page can be turned off in Settings.
- Notifications for direct messages, mentions of you, @all, @here and @channel, and your keywords, from all the servers you are logged in to. Tap one to open the message in its chat. It goes away when you have read the chat, also on another device. Muted chats and Do Not Disturb are respected. Settings has a switch for each kind, for showing the text of the message, and for turning them all off.
- Notifications as set in Mattermost (Settings → Notifications, off by default): FjordTalk follows your mobile push notification settings in Mattermost, for all chats and for each chat. Then you are also told about every message in chats set to "All new messages" and about replies in threads you follow, and nothing comes where Mattermost is set to send none.
- What notifications need: FjordTalk must be running, for example minimised on Home. While the phone sleeps they can be some minutes late. FjordTalk keeps a connection to each server, which uses some battery, and Mattermost then shows you as Away rather than Offline, and as Online for a few minutes after each new connection, unless you have set your status yourself.
- Drafts: what you write but do not send is kept and synced with Mattermost's web and desktop apps and with FjordTalk on your other devices (Mattermost's own mobile app keeps its drafts to itself). Syncing can be turned off in Settings; that is your own setting in Mattermost, so it applies to the web and desktop apps too. Chats with a draft are on top of the chat list.
- Message priority: Important in the tool row below the text box in a chat marks your message as important or urgent, when the server has that turned on. Replies have no priority in Mattermost. Others' important and urgent messages have the same label.
- Scheduled messages: Later in the tool row below the text box in a chat lets the server send your message, with its files, tomorrow or on Monday at nine or at any other time, also when the phone is off. The messages that wait are in the chat list, those scheduled in Mattermost's own apps too; tap one to delete it. This needs Mattermost 10.3 or newer with a license and scheduled messages turned on; otherwise the tool row does not have it.
- Favorites, categories and muted chats are the same as in Mattermost on your other devices. Tap a category's header to collapse or open it; hold a chat to make it a favorite, mute it or move it to another category. (New categories are made in Mattermost's web or desktop app.)
- Search the chat list: the search bar on top (with a search button) finds channels and direct messages by name.
- About me (pulley menu of Teams and of the chat list): your picture and profile, your custom status (In office, Home Office, Out sick, Vacation), and your status - Online, Away, Do Not Disturb or Offline - which is saved on the server and applies on all your devices.
- Timed statuses (About me): Do Not Disturb can end after 30 minutes, 1 hour or tomorrow at 09:00, and the server then puts your status from before back. A custom status can be cleared after 30 minutes, 1 hour, 4 hours, today or this week. Both show when they end.
- Status from Nextcloud (Settings): your status follows the working hours and absence you set in Nextcloud - Away outside working hours, Online when work starts, and the custom status Vacation while you are absent. You give the address of your Nextcloud server and log in as usual in the web browser, with single sign-on if your workplace uses it. The status is set on every Mattermost server you are logged in to, and shows in all your Mattermost apps there.
- In a meeting from Nextcloud calendar (Settings): your custom status is In a meeting while you have a meeting in the Nextcloud calendars you choose, until the meeting ends. All-day events, cancelled events, events marked as free and declined invitations do not count, and only the times of the meetings are used. Afterwards In office or Home Office comes back.
- The statuses from Nextcloud are checked every 5 minutes while FjordTalk is running, also in the background. Do Not Disturb, Offline, Out sick and a custom status of your own are never replaced. The working hours are set in Nextcloud under Personal settings → Availability.
- What Nextcloud needs: the OCS API is part of every Nextcloud server and needs no extra app. Absence (OCS) needs Nextcloud 28 or newer, calendars and working hours use CalDAV, and sharing files needs file sharing with links turned on.
- Share files from Nextcloud (Settings, for each Mattermost server): Attach → From Nextcloud in a chat lets you browse your files in Nextcloud and adds a link to the file or folder you choose to your message, with a password and an expiry date if you like or if the server requires it.
- Group messages (direct chats with more than two people): channel info lists the shared files with an icon for each kind (picture, PDF, Markdown, …) - tap one to see its message - and can convert the chat to a private channel (push-up menu).
- Channel info (swipe left in a chat) lists all members with their profile pictures, administrators first.
- Profiles: tap a name or profile picture in a chat, or a member in Channel info, to see the person's picture, username, full name, nickname, position and local time (with how many hours ahead or behind you they are), and "Send message" to open or start a direct message with them. In a direct message the same details, plus the files you have shared, are in the chat's info page (swipe left).
- Slash commands: start a message with "/" to see the server's commands (/away, /invite, /join, /msg, /mute, /shrug and those of plugins and integrations) with what they do; once a command is written, what the server suggests for it. Sending runs the command; its answer shows in the chat (only to you), /join and /msg open the chat they lead to, and /leave goes back to the chat list.
- Polls (the Matterpoll plugin on the server): write /poll alone to fill in a form with the question, the answers and the settings, or /poll "Question" "Answer 1" "Answer 2" to make one at once. Tap an answer to vote; Add Option, End Poll and Delete Poll work as in Mattermost. The same goes for other integrations: messages with attachments (title, text, fields, a colored bar) show their buttons and menus, and the forms (interactive dialogs) they open are shown and sent. Menus of users or channels from the server are not supported yet.
- App lock: lock FjordTalk with a PIN code of 4 to 8 digits (Settings → App lock). It is asked for when the app starts and when you come back to it, at once or after 1, 5 or 15 minutes or an hour. While locked, the cover shows only the number of unread messages. After 5 wrong tries you must wait before trying again. Only a salted hash of the PIN is stored. If you forget the PIN, you can log out of all servers and Nextcloud, which turns the lock off.
- The chat list keeps itself up to date while it is open: unread counts per channel and direct message, new chats.
- New messages appear live in the open chat, and edited or deleted ones change at once; what you missed without a connection is fetched when it is back.
- Shows who is typing in the open chat, and tells the others when you type.
- AI agents: when the server has [Mattermost Agents](https://github.com/mattermost/mattermost-plugin-agents), they are on top of the chat list. Tap them to write with an agent; its name and language model are above the conversation. Swipe left to see all the agents you may use, with the language model of each, and choose another one. In Mattermost the administrator gives each agent its model, so you choose the model by choosing the agent. The answer appears as it is written; "Stop" ends it and "Regenerate" writes it anew. "New conversation" is in the push-up menu; earlier conversations are in the direct chat with the agent. What you write is sent to the AI service the administrator has chosen; FjordTalk itself has no AI and no keys. When an agent asks for approval to use a tool, give it in Mattermost's web or desktop app for now.
- Agents in any chat: typing @ suggests the AI agents first, marked "AI agent". Mention one in a channel, group message or thread and it answers there in a thread (Mattermost Professional or higher). If you answer an agent in a thread without mentioning it, Mattermost's reminder appears with a "Bring in" button that lets the agent answer after all. The message menu of an answer you asked for has "Stop the answer" while it is written, and in a direct chat "Regenerate the answer".
- Summaries: "Summarize" in a chat's push-up menu lets the chosen agent sum up the unread messages, the last 7 or 14 days, or chosen dates (at most 14), with an instruction of your own if you like; "Summarize the thread" is in the menu of a message in a thread. The summary opens in the conversation with the agent, where you can ask more about it (Mattermost Professional or higher).
- Rewrite with AI (AI in the tool row of a chat): the chosen agent makes the message you are writing shorter, longer, better written, simpler or summed up, fixes spelling and grammar, translates it into English or your phone's language, or follows your own instruction. You see the new text beside the old before it is used, and can undo it from the push-up menu. With nothing written, "Write with AI" writes a message from your instruction.
- Skills of Mattermost Agents: "Skills" in the push-up menu of the conversation with an agent, or "Run a skill" in any other chat, fills in a skill's text with the chat, the agent and you. In the conversation with the agent, tapping a skill runs it at once; hold it and choose "Edit before sending" to change the text first. In other chats the skill goes into your message with the agent mentioned first, and you send it yourself. Pinned skills run at once too; they are buttons while a conversation with an agent is empty. Agents also use your skills by themselves when a request matches. Skills are made and pinned in Mattermost's web or desktop app.
- Emoji reactions on messages (badges over the bubble's corner; tap to add or remove yours), and a message menu with "React with emoji" and "Reply" (threaded).
- See who reacted: hold a reaction, or choose "See who reacted" in the message menu. The list shows everyone with their emoji; the row at the top filters by emoji. Tap a person to see their profile. Reactions from others show up at once.
- Threads: tap "2 replies" on a message, the line above a reply, or "Read messages threaded" in the message menu to see and answer a thread on its own page; "Back to the chat" leads back. Replies are shown in the chat too.
- Older messages are loaded as you scroll up.
- The message menu also saves a message, marks the chat as unread from a message on, copies the text or a link, and edits or deletes your own messages.
- Saved messages (pulley menu of Teams and of the chat list): the messages you have saved on each server, the same as in Mattermost on your other devices. Tap one to see it in its chat.
- Search messages (pulley menu of the chat list): searches the messages of the team on the server, as in Mattermost. All the words must be in a message; "exact words" in quotes, -word leaves out messages with that word, from:username for one person's messages, in:channel for one channel, and on:, after: or before: a day (YYYY-MM-DD). The tips under the search bar add these; while writing from: or in: people and channels are suggested, and days are picked in a calendar. More results come as you scroll. Tap one to see it in its chat.
- Emoji in Mattermost's own emoji set: pick them in the emoji picker (search, categories, frequently used) from the rich text editor; emoji in messages show as Mattermost's pictures.
- Suggestions while you write: type `@` for the people in the chat and for `@all`, `@channel` and `@here`, `~` for channels, and `:` and two letters for emoji. Tap one to put it into your message. People outside the chat are suggested once you have typed a letter, and marked as such.
- Write in a simple three-line text box, or switch on the rich text editor (headings, bold, italic, links, lists) with Rich text in the tool row; rich text is sent as Markdown.
- Messages are shown as chat bubbles that follow the ambience (dark or light), grouped by person and day.
- Tap a chat to read its latest messages (with Markdown formatting) and write new ones in a Markdown editor with formatting buttons, preview and Send.
- Unified Unreads (turn on in Settings): the unread chats of all your servers on one page, by public channels, private channels and direct messages.
- Several Mattermost servers at once: add one from the pulley menu, pick between them on the Servers page to the left of Teams. Saved servers make logging in again quick.
- The session is remembered between app starts. The pulley menu on the Teams page has About, Log out and Refresh.

## Building

FjordTalk uses CMake and the [Sailfish SDK](https://docs.sailfishos.org/Tools/Sailfish_SDK/):

```bash
sfdk config --push target SailfishOS-latest-aarch64   # or -armv7hl
sfdk build
sfdk deploy --sdk
```

GitHub Actions builds RPMs for armv7hl and aarch64 on every push (`.github/workflows/build.yml`).

The app icon is drawn by `tools/render-icon.py` (needs Python 3 with Pillow), which writes `icons/` and `qml/images/logo.png`.

## License

FjordTalk is licensed under the [Apache License 2.0](LICENSE), the same license as [Mattermost Mobile](https://github.com/mattermost/mattermost-mobile), on which it is based. See [NOTICE](NOTICE).

Mattermost is a trademark of Mattermost, Inc. FjordTalk is an independent project and is not affiliated with or endorsed by Mattermost, Inc.
