// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CALLSWATCHER_H
#define FJORDTALK_CALLSWATCHER_H

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QRectF>
#include <QSet>
#include <QStringList>
#include <QVariantMap>
#include <QTimer>
#include <QUrl>

class ApiClient;
class UserDirectory;
struct ApiResponse;

// Which chats on the active server have a Mattermost Calls call going on,
// and who is in it. Calls is a plugin on the server ("com.mattermost.calls",
// or "com.mattermost.calls_v2"); this only uses its REST API and its
// WebSocket events, as Mattermost Mobile does:
// - after login, GET /api/v4/plugins/webapp tells whether the server has
//   it, and which version: 2.0.0 or newer uses LiveKit, older ones rtcd;
// - GET /plugins/{id}/channels?mobilev2=true lists the calls going on, again
//   every RefreshSeconds while the app is in front and when it comes to the
//   front (the chat list has no WebSocket of its own);
// - GET /plugins/{id}/{channel}?mobilev2=true the call of one chat, when it
//   is opened;
// - the events of the open chat's WebSocket (TypingWatcher's callsEvent):
//   call_start, call_end, user_joined, user_left, call_state.
// Nothing here sends or receives sound: that comes later (docs/CALLS-PLAN.md).
// QML: "calls".
class CallsWatcher : public QObject
{
    Q_OBJECT
    // The server has Calls.
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    // The plugin's version, e.g. "2.0.18"; empty without Calls.
    Q_PROPERTY(QString version READ version NOTIFY availableChanged)
    // "livekit" (Calls 2.x) or "rtcd" (older); empty without Calls.
    Q_PROPERTY(QString transport READ transport NOTIFY availableChanged)
    // Grows when a call starts, ends or changes, for QML bindings.
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    // The call the user is in (0.49), as CallEngine (qml/call) keeps it:
    // { channelId, channelName, channelType, phase, active, inCall, muted,
    //   seconds, people: [{ user, self, muted, speaking, name, avatarUrl }],
    //   speakingText, problem, endText, canPlayAudio, notice }.
    // Empty without a call. Only CallEngine writes it.
    Q_PROPERTY(QVariantMap current READ current WRITE setCurrent NOTIFY currentChanged)
    // The server rings for calls in direct and group messages (the Calls
    // plugin's EnableRinging, GET /plugins/{id}/config).
    Q_PROPERTY(bool ringing READ ringing NOTIFY availableChanged)
    // A call someone else started in a direct or group message that rings
    // for the user now (0.50, mockup K3), as Mattermost Mobile decides it:
    // { channelId, callId, callerId, callerName, avatarUrl, channelName,
    //   channelType ("D" or "G"), server }. Empty when nothing rings.
    Q_PROPERTY(QVariantMap incoming READ incoming NOTIFY incomingChanged)
    // The server lets people send video (the Calls plugin's EnableVideo,
    // GET /plugins/{id}/config); 0.52.
    Q_PROPERTY(bool videoEnabled READ videoEnabled NOTIFY availableChanged)
    // Where CallPage wants the call's video, in scene coordinates; empty
    // when no video is to be shown. Only CallPage writes it, CallEngine
    // puts the web view there (0.52).
    Q_PROPERTY(QRectF videoArea READ videoArea WRITE setVideoArea NOTIFY videoAreaChanged)

public:
    static constexpr int RefreshSeconds = 60;
    // As Mattermost Mobile's RING_LENGTH.
    static constexpr int RingSeconds = 30;

    CallsWatcher(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    bool available() const;
    QString version() const;
    QString transport() const;
    int revision() const;
    void setUserId(const QString &userId);
    QVariantMap current() const;
    bool ringing() const;
    QVariantMap incoming() const;
    void setCurrent(const QVariantMap &current);
    bool videoEnabled() const;
    QRectF videoArea() const;
    void setVideoArea(const QRectF &area);
    // The chats with a call going on (for the cover).
    Q_INVOKABLE QStringList ongoing() const;
    // Where calls/call.html and its scripts are installed.
    void setPageFolder(const QString &folder);

    // A call is going on in the chat.
    Q_INVOKABLE bool inCall(const QString &channelId) const;
    // When it started (ms since 1970); 0 without a call.
    Q_INVOKABLE double startedAt(const QString &channelId) const;
    // The call's thread: its "custom_calls" post. Empty without a call.
    Q_INVOKABLE QString threadId(const QString &channelId) const;
    // How many people are in it (one person on two devices counts once).
    Q_INVOKABLE int peopleCount(const QString &channelId) const;
    // "kari and ola", "kari, ola and 3 others", with "you" for the user.
    Q_INVOKABLE QString peopleText(const QString &channelId) const;
    // The same for the user ids a call post lists as its participants.
    Q_INVOKABLE QString namesText(const QStringList &userIds) const;
    // What a call's post shows (CallCard): { title, subtitle, active }.
    // call: the post's "call" role (Post::call); own: the user wrote it,
    // that is started the call; author: who did.
    Q_INVOKABLE QVariantMap card(const QString &channelId, const QString &postId,
                                 const QVariantMap &call, bool own,
                                 const QString &author) const;
    // The "call going on" banner's line: "kari and ola · 12:40".
    Q_INVOKABLE QString bannerText(const QString &channelId) const;
    // Starts or joins the chat's call on a Calls 2.x server: POST
    // /plugins/{id}/livekit-token gives the LiveKit room's address and a
    // token for it; sessionReady() or sessionFailed() follows. The token is
    // only handed on, never logged.
    Q_INVOKABLE void requestSession(const QString &channelId);
    // The page for a call's sound, made anew in the cache with its scripts
    // inside (CallPageWriter); empty when it could not be written.
    Q_INVOKABLE QUrl pageUrl();
    // What the pages ask of the call; CallEngine does it.
    Q_INVOKABLE void join(const QString &channelId, const QString &channelName,
                          const QString &channelType);
    Q_INVOKABLE void leave();
    Q_INVOKABLE void setMuted(bool muted);
    Q_INVOKABLE void startAudio();
    // Shows the call page (CallPage) on top.
    Q_INVOKABLE void showCall();
    // The test report of the call (as 0.48's): saved in Documents, or copied.
    Q_INVOKABLE void makeReport(bool save);
    // In the call (0.51), for CallEngine: a raised hand (LiveKit attribute
    // "raised_hand") and a reaction (LiveKit data, topic "reaction").
    Q_INVOKABLE void raiseHand(bool up);
    // The user's camera in the call (0.52, when videoEnabled).
    Q_INVOKABLE void setCamera(bool on);
    Q_INVOKABLE void switchCamera();
    Q_INVOKABLE void sendReaction(const QString &name, const QString &unified,
                                  const QString &literal);
    // What the server says about the chat's call: { callId, hostId,
    // recording, transcribing, captioning }. Empty without a call.
    Q_INVOKABLE QVariantMap callInfo(const QString &channelId) const;
    // A host's action on the chat's call (Mattermost Mobile's host
    // controls): "mute", "lower-hand", "remove" (sessionId), "make"
    // (userId), "mute-others", "end". hostActionFailed() on an error.
    Q_INVOKABLE void hostAction(const QString &channelId, const QString &action,
                                const QString &sessionId, const QString &userId);
    // Someone in a call: { name, avatarUrl, own }; the name is fetched if
    // it is not known yet (changed() follows).
    Q_INVOKABLE QVariantMap person(const QString &userId);
    // The incoming call: answered (joins it and shows the call page), or
    // declined (POST /plugins/{id}/calls/{channel}/dismiss-notification, so
    // the user's other devices stop ringing too).
    Q_INVOKABLE void answerIncoming();
    Q_INVOKABLE void declineIncoming();
    // Asks the server about one chat's call now.
    Q_INVOKABLE void refreshChannel(const QString &channelId);

public slots:
    // A new login, logout or server: forgets everything and asks the new
    // server whether it has Calls.
    void restart();
    void clear();
    void refresh();
    // An event from the WebSocket; those of other plugins are ignored.
    void onEvent(const QString &event, const QJsonObject &data, const QJsonObject &broadcast);
    // From a notification's buttons (UrlHandler): only for the call that
    // rings now.
    void answerCall(const QString &channelId);
    void declineCall(const QString &channelId);

signals:
    void availableChanged();
    void changed();
    void sessionReady(const QString &channelId, const QString &url, const QString &token,
                      const QString &sessionId);
    void sessionFailed(const QString &channelId, const QString &errorText);
    void currentChanged();
    void videoAreaChanged();
    // The cover asked to turn the camera on or off, or to change it.
    void cameraRequested(bool on);
    void switchCameraRequested();
    void incomingChanged();
    void joinRequested(const QString &channelId, const QString &channelName,
                       const QString &channelType);
    void leaveRequested();
    void muteRequested(bool muted);
    void startAudioRequested();
    void showRequested();
    void reportRequested(bool save);
    void raiseHandRequested(bool up);
    void reactionRequested(const QString &name, const QString &unified, const QString &literal);
    void hostActionFailed(const QString &errorText);
    // From the WebSocket, for CallEngine: a host muted, lowered the hand
    // of, or removed a session; a live caption.
    void hostMuted(const QString &channelId, const QString &sessionId);
    void hostLoweredHand(const QString &channelId, const QString &sessionId);
    void hostRemoved(const QString &channelId, const QString &sessionId);
    void captionReceived(const QString &channelId, const QString &userId, const QString &text);

private:
    struct Call
    {
        QString id;
        double startAt = 0;
        QString threadId;
        QString ownerId;
        QString hostId;
        bool recording = false;
        bool transcribing = false;
        bool captioning = false;
        QSet<QString> dismissed; // users who declined its ringing
        QHash<QString, QString> sessions; // session id -> user id
    };

    void onPlugins(const ApiResponse &response, int generation);
    void onChannels(const ApiResponse &response, int generation);
    void onChannel(const ApiResponse &response, const QString &channelId, int generation);
    void onSession(const ApiResponse &response, const QString &channelId, int generation);
    void onConfig(const ApiResponse &response, int generation);
    void considerIncoming(const QString &channelId);
    void onIncomingChannel(const ApiResponse &response, const QString &channelId,
                           const QString &callId, int generation);
    void endIncoming();
    static Call callFromJson(const QJsonObject &json);
    Call keepKnown(const QString &channelId, Call call) const;
    QStringList usersIn(const Call &call) const;
    void learnNames(const QStringList &userIds);
    void touch();
    void followApplication();
    QString route(const QString &path) const;

    ApiClient *m_api;
    UserDirectory *m_users;
    QString m_userId;
    QString m_pluginId; // empty: the server has no Calls
    QString m_version;
    QString m_pageFolder;
    QVariantMap m_current;
    QSet<QString> m_askedNames;
    bool m_ringing = false;
    bool m_videoEnabled = false;
    QRectF m_videoArea;
    QVariantMap m_incoming;
    QSet<QString> m_rung; // calls that rang already, by call id
    int m_pages = 0;
    QHash<QString, Call> m_calls; // by channel id
    QTimer m_refresh;
    int m_revision = 0;
    int m_generation = 0; // replies from before restart() are dropped
};

#endif // FJORDTALK_CALLSWATCHER_H
