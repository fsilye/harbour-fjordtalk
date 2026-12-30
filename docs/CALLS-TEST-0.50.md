<!-- Copyright (c) 2026 Frank Paul Silye -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Test av 0.50: ringing

Ringing krever at serveren har ringing på (Calls-innstillingen «Enable call
ringing», EnableRinging). Uten den ringer verken Mattermost Mobile eller
FjordTalk. Testen trenger en annen bruker på datamaskinen, eller en ekstra
konto du selv logger inn med der, i en direktemelding med deg.

1. FjordTalk i front: start en samtale fra datamaskinen i direktemeldingen.
   Telefonen ringer, og siden «Samtale i FjordTalk» viser hvem som ringer.
2. Trykk **Svar**: samtalesiden åpnes og du er med.
3. Ring igjen og trykk **Avvis**: ringingen stopper, og samtalen går videre
   uten deg. Stopper ringingen på dine andre enheter også?
4. FjordTalk i bakgrunnen: ring igjen. Kommer det et varsel med **Svar** og
   **Avvis**, og ringer telefonen?
5. La det ringe uten å svare: ringingen stopper etter 30 sekunder.
6. Sett statusen din til Ikke forstyrr: det skal ikke ringe, men siden eller
   varselet vises.
7. Start en samtale fra FjordTalk i en direktemelding: du hører ringetonen
   til den andre blir med.

Svar særlig på: ringte det med skjermen av, og hørtes ringetonen ut?
