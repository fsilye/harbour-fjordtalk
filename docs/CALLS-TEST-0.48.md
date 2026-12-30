<!-- Copyright (c) 2026 Frank Paul Silye -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Stoppunkt 0.48: lyd i en Calls-samtale

Denne testen avgjør om vei A holder (docs/CALLS-PLAN.md): lyden går gjennom
livekit-client i en skjult nettvisning, og resten er Silica. Holder den ikke,
ser vi på vei C (lyd i C++).

**Første forsøk (0.48, 30. desember 2026):** Serveren startet samtalen
(Calls 2.0.18, LiveKit), men lydsiden svarte aldri appen, og tilstanden ble
stående på «loading». I 0.48.1 lager FjordTalk lydsiden som én fil i cachen
med livekit-client inni, slik PDF-visningen gjør. Linjen «Sound page» i
rapporten viser om siden ble lastet, hvor ofte den svarte, og eventuelle
skriptfeil.

**Andre forsøk (0.48.1):** Siden ble lastet, og nettvisningen svarte 27 av
28 ganger, men alltid med et tomt svar. I 0.48.2 gir siden sin tilstand
gjennom sidetittelen og tar imot kommandoer gjennom et attributt. Test med
0.48.2. «Sound page»-linjen viser nå hvor mange tilstander som kom fram.

**Tredje forsøk (0.48.2):** Samtale med seg selv (telefon og laptop i samme
rom), 1 min 8 s. Tilkoblet etter 1,5 s. Gecko holdt lyden tilbake til
**Start lyden** ble trykket (21 s); deretter gikk lyd begge veier, og
mikrofonen ble tillatt uten dialog. Lyden var bra. CPU: FjordTalk 18 % av én kjerne i
snitt, telefonen 14 %; minne ca. 550 MB. Ekko, men det kommer av at de to
enhetene hørte hverandre i samme rom, og sier ikke noe om ekkodempingen.
Samtalen brøt da laptopen gikk ut (LiveKit: rommet slettet), trolig fordi
serveren ikke regner telefonen som deltaker; det må 0.49 løse. Gjenstår:
10 minutter med en annen person eller hodetelefoner, skjermen av, øre
eller høyttaler.

## Det du trenger

- FjordTalk 0.48.2 på telefonen.
- En Mattermost-server med Calls 2.x. Testmenyen vises bare da.
- En annen person, eller deg selv, på en datamaskin med Mattermost, i den
  samme direktemeldingen. Gratisutgaven har bare én-til-én-samtaler, opptil
  40 minutter.
- Fullt batteri helst, og telefonen **ikke** til lading, ellers blir
  batterimålingen meningsløs.

## Slik tester du

1. På datamaskinen: start en samtale i direktemeldingen.
2. I FjordTalk: åpne den samme chatten, skyv opp og velg
   **Calls-test (bare lyd)**.
3. Vent til Tilstand er «I samtalen». Hører du den andre? Se på
   «Første lyd etter».
4. Trykk **Mikrofon på**. Hører den andre deg?
5. Snakk i omtrent 10 minutter:
   - noen minutter med telefonen mot øret, og noen med høyttaler, hvis du
     får det til;
   - slå av skjermen i 2–3 minutter, og snakk videre. Går lyden fortsatt
     begge veier?
   - bytt en kort stund til en annen app og tilbake.
6. Fyll inn **Hva du hørte**: hvor lyden kom fra, ekko hos den andre og
   lydkvalitet.
7. Dra ned og velg **Lagre rapporten i Dokumenter**. Filen heter
   `FjordTalk-calls-test-<dato>-<tid>.txt`.
8. Trykk **Forlat**, eller gå tilbake.

Hvis «Start lyden» dukker opp, har Gecko holdt lyden tilbake. Trykk den og
noter om lyden da kom.

## Hva rapporten inneholder

Bare tilstander, tider og tall: tid til tilkobling og første lyd, hvor mange
andre som var med, gjenoppkoblinger, CPU, minne, batteri, valgene dine og en
tidslinje. Ingen navn, id-er, adresser eller tokens.

Send meg filen eller innholdet, eller skriv det viktigste:

- Kom lyden, og hvor fort?
- Lyden ved øret eller i høyttaleren?
- Ekko hos den andre?
- Holdt lyden når skjermen var av?
- CPU i snitt og batteriforbruket over 10 minutter.

## Beslutning

Når rapporten er inne, skrives beslutningen (vei A eller C) her, med tallene.
