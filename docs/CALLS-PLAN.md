# Plan: Mattermost Calls i FjordTalk

Skrevet 29.12.2026, etter FjordTalk 0.44. 0.47 (samtaler synlige, uten lyd) er bygget etter mockup K1 og K4, og 0.48 (testsiden for stoppunktet, se CALLS-TEST-0.48.md). Stoppunktet viste 30.12.2026 at vei A virker (god lyd, tilkoblet på 1,5 s); 0.49 (lydsamtaler, K1, K2, K4, K5) er bygget samme dag, uten høyttaler/øre-valg (se usikkert 3), og 0.50 (ringing, K3) også, og 0.51 (hånd opp, reaksjoner, opptak/teksting, vertskontroller; «stopp skjermdeling» venter til 0.52), og 0.52 (se skjermdeling og video, eget kamera i direktemeldinger, stopp skjermdeling for verten, og ringing og pågående samtaler på coveret med Svar og Avvis). Ringing virker bare mens FjordTalk er i gang og har forbindelse til serveren: uten push-varsler kan en lukket app ikke ringe. Resten er ikke bygget ennå.
0.45 ble ikonraden under tekstfeltet (mockup B) og 0.46 statusprikker på brukerbildene, så Calls begynner på 0.47.

## 1. Hva Mattermost Calls er nå

- **Calls er et tillegg (plugin) på serveren.** Calls 2.x (nyeste er v2.0.18,
  desember 2026) krever Mattermost 11.1 eller nyere.
- **Calls 2.x bruker LiveKit som medieserver.** Eldre Calls 1.x brukte
  Mattermosts egen `rtcd`. Mattermost Mobile velger etter Calls-versjonen:
  2.0.0 eller nyere gir LiveKit, eldre gir rtcd.
- **Med LiveKit henter klienten en økt over REST** (`livekit-token`: adresse,
  token, økt-id og samtalens tilstand). Deretter kobler den seg rett til
  LiveKit-rommet. Rekk opp hånden og reaksjoner går som rommets attributter og
  meldinger.
- **Med rtcd går signaliseringen over Mattermosts websocket:**
  - `join`, `leave`, `mute`, `unmute`, `raise_hand`, `react`, `reconnect`;
  - SDP sendes zlib-komprimert i msgpack-rammer;
  - ICE går hver for seg;
  - gjentilkobling bruker den opprinnelige tilkoblings-id-en.
- **REST under `/plugins/com.mattermost.calls/…`:**
  - `version`, `config`, `channels`, `{kanal}`, `turn-credentials`;
  - `calls/{id}/end`, `recording/start|stop`, `dismiss-notification`;
  - vertskontroller: `host/make`, `mute`, `mute-others`, `screen-off`,
    `lower-hand`, `remove`.
- **Hva serverens utgave tillater:**
  - Gratis (Entry/Team Edition): bare én-til-én-samtaler, opptil 40 minutter.
  - Gruppesamtaler krever Professional eller høyere.
- **Video er eksperimentelt** og bare i direktemeldinger, når administrator
  har slått på `EnableVideo`. Mattermost Mobile sender ikke video. Den viser
  bare andres delte skjerm.

## 2. Lisens og clean room

| Kilde | Lisens | Bruk i FjordTalk |
|---|---|---|
| Mattermost Mobile (`app/products/calls`) | Apache-2.0 | Forbildet, som for resten av FjordTalk |
| Calls-tillegget (server og webapp) | AGPL-3.0 eller kommersiell | **Kopieres ikke.** Vi bruker bare REST og websocket-hendelsene |
| livekit-client (JavaScript) | Apache-2.0 | Kan pakkes med appen, slik PDF.js er nå. Føres i NOTICE |
| harbour-mattermost, ChatMatters | – | Brukes aldri (fast regel) |

## 3. Hvordan lyden og bildet skal gå

| Vei | Hvordan | Fordel | Ulempe |
|---|---|---|---|
| **A. Egen side i Sailfish WebView** | En skjult WebView kjører vår egen lille side med livekit-client. C++ henter økten over REST og gir siden adresse og token. Hele brukerflaten er Silica | Gecko har WebRTC med ekkokansellering. FjordMeet viste 22.12.2026 at WebRTC i Gecko virker på telefonen. FjordTalk bruker WebView allerede (PDF) | Lydvalg (øre eller høyttaler) er vanskeligere. Det er ikke testet om livekit-client virker i Sailfish sin Gecko-versjon |
| B. Mattermosts egen nettside i WebView | Som FjordMeet sin vei A | Lite arbeid | Ser ikke ut som Sailfish. Innlogging i nettvisningen. Mattermost sin nettside er tung på telefon |
| C. Native C++ (LiveKit sitt C++-SDK eller libdatachannel + Opus + PulseAudio) | All media i C++ | Full kontroll over lyd og bakgrunn | Mye arbeid. LiveKit sitt SDK bygger på libwebrtc, som er svært tungt å bygge for Sailfish. Ekkokansellering må vi lage selv |

**Valg:** vei A, prøvd i stoppunktet (0.48) før noe mer bygges. Holder den
ikke, ser vi på C.

For servere med **Calls 1.x** gjør vi signaliseringen i C++ over FjordTalks
egen websocket (msgpack + zlib). Media går gjennom `RTCPeerConnection` i den
samme skjulte siden. Dette bygges bare hvis dine servere fortsatt har 1.x
(trinn 0.54).

## 4. Trinn

Hvert trinn er en versjon. Rettelser blir 0.x.y.

| Trinn | Innhold | Ferdig når |
|---|---|---|
| **0.47** | **Samtaler synlige, uten lyd.** Finn ut om serveren har Calls, og hvilken versjon og transport (`version`, `config`). «Samtale pågår» i chatlisten og øverst i chatten, med hvem som er med. Samtalemeldinger (`custom_calls`) vises som kort: startet, varighet, deltakere. Live gjennom websocket-hendelsene (samtale startet eller sluttet, noen kom eller gikk) | Kortene og «pågår» stemmer med Mattermost på PC |
| **0.48** | **Stoppunkt: prøv vei A.** En testside fra chattens meny blir med i en samtale med bare lyd: livekit-client i skjult WebView, mikrofon. Målinger: tid til lyd, CPU, batteri over 10 minutter, ekko på høyttaler, om samtalen overlever at skjermen slukker | Beslutning: vei A eller C, skrevet ned med målinger |
| **0.49** | **Lydsamtaler.** Start eller bli med i direktemeldinger, grupper og kanaler. Samtalesiden (Silica): deltakere med bilde, hvem som snakker, tid, demp, øre eller høyttaler, Forlat. Nærhetssensoren slukker skjermen ved øret. Telefonen holdes våken. Samtalelinje i chatten mens du er med. Cover under samtale. Varsler hvis gratisgrensen (40 min, bare én-til-én) eller lisensen stopper samtalen | En samtale på 30 minutter uten brudd |
| **0.50** | **Ringing.** Innkommende samtale i en direktemelding eller gruppe gir varsel med Svar og Avvis og ringelyd (ngfd, som i FjordMeet). Ringetone mens vi ringer ut. «Avvis» kaller `dismiss-notification`. Følger `EnableRinging` på serveren | Ringing virker med Mattermost på PC i begge retninger |
| **0.51** | **I samtalen.** Rekk opp hånden, reaksjoner, melding om opptak, transkripsjon og live-teksting når serveren har det. Vertskontroller for verten: demp én eller alle, fjern, gjør til vert, senk hånden, stopp skjermdeling, avslutt for alle | Alt fungerer mot en samtale fra PC |
| **0.52** | **Se skjermdeling og video.** Se det andre deler. Video i direktemeldinger når `EnableVideo` er på: se den andre og send fra fram- eller bakkameraet | Skjermdeling fra PC vises leselig på telefonen |
| **0.53** | **Robusthet.** Bytte mellom wifi og mobil under samtalen, gjentilkobling, TURN (`turn-credentials`), samtale mens appen er i bakgrunnen, Bluetooth-headset | **Stoppunkt:** samtale mens telefonen bytter nett |
| **0.54** | *Bare hvis nødvendig:* Calls 1.x (rtcd) med egen signalisering | En lydsamtale på en server med Calls 1.x |
| senere | Telefonsamtaler gjennom serverens SIP-trunk (`phone-call`), hvis serveren har det | |

## 5. Det som må på plass rundt koden

- **Sailjail:** `Microphone` fra 0.48, og `Camera` fra 0.52.
- **Distribusjon:** Chum og OpenRepos. Harbour tillater ikke mikrofon i en
  WebView.
- **Testserver:**
  - Mattermost 11 med Calls 2.x og en LiveKit-server i Docker på PC-en;
  - en egen testbruker uten ekte data;
  - om mulig en prøvelisens for Professional, for gruppesamtaler.
- **NOTICE:** livekit-client og versjonen av den.
- **Personvern i logger:** ingen navn, tokens eller rom-id-er, bare tilstand
  og tider.

## 6. Usikkert, må sjekkes

1. Hvilken Calls-versjon og utgave dine servere har. Med gratisutgaven blir
   det bare én-til-én, opptil 40 minutter.
2. Om livekit-client kjører i Gecko-versjonen til Sailfish 5.x (stoppunkt
   0.48). Testtelefonen har Sailfish OS 5.3.0.28 med Gecko ESR 153, så
   moderne JavaScript og WebRTC er på plass der. Eldre Sailfish-versjoner kan
   ha en eldre Gecko; calls/call.html legger derfor inn `Object.hasOwn` når den
   mangler. Stoppunktet 30.12.2026 viste at det virker (Calls 2.0.18).
3. Lyd til øret eller høyttaleren fra Gecko. FjordMeet hadde samme spørsmål.
   Gecko velger ikke dette selv, og FjordTalk kan ikke styre det uten å gå
   utenom nettvisningen; derfor har 0.49 ikke Høyttaler-knappen fra K2 ennå.
   Første ekte samtale (30.12.2026, 13 min med en Mattermost-ansatt, 0.50):
   lyden kom på øret, ikke i høyttaleren, og kvaliteten var svært god. En
   Høyttaler-knapp må altså kunne flytte lyden *til* høyttaleren.
4. Om lyden fortsetter når FjordTalk er i bakgrunnen og skjermen er slukket.
