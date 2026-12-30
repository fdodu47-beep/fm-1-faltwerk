# Faltwerk für den FM-1

**▶ [Faltwerk im Browser spielen](https://doeklong.de/assets/projekte/fm-1/faltwerk.html)** (ohne FM-1, ohne Installation) ·
**[Video ansehen](https://www.youtube.com/watch?v=E0xhIRNR4S4)** (1:27, Pochwerk, Unterwerk und Faltwerk) ·
[Alle drei Synths auf doeklong.de](https://doeklong.de/fm-1/)

*English:* [play Faltwerk in your browser](https://doeklong.de/assets/projekte/fm-1/faltwerk.html) ·
[watch the video](https://www.youtube.com/watch?v=E0xhIRNR4S4) · [about all three synths](https://doeklong.de/en/fm-1/)

**Eine alternative Firmware für den M-VAVE FM-1 mit West-Coast-Synthese** – frei nach den tragbaren „Easel“-Instrumenten
von der Westküste: ein Complex Oscillator mit Wavefolder, ein Low Pass Gate mit Vactrol-Verhalten, ein Pulser, eine
5-stufige Sequenzspannung, eine Zufallsquelle und eine Patchbay, die alles verbindet. Spielbar auf den Tasten, synchron zu
MIDI-Clock und im Browser.

> Bis Version 0.3 hieß dieses Projekt „FM-1 WESTCOAST“. Gespeicherte Kits und Kit-Dateien bleiben gültig.
>
> Inoffiziell. Nicht verbunden mit, unterstützt oder freigegeben von Buchla, Buchla USA oder M-VAVE. „M-VAVE“ und „FM-1“
> sind Marken ihrer Inhaber. Firmware-Installation auf eigenes Risiko.

<p align="center">
  <img src="docs/faltwerk-screen-osc.png" width="240" alt="Seite OSC">
  <img src="docs/faltwerk-screen-lpg.png" width="240" alt="Seite LPG">
  <img src="docs/faltwerk-screen-seq.png" width="240" alt="Seite SEQUENCER">
  <img src="docs/faltwerk-screen-patchbay.png" width="240" alt="Seite PATCHBAY">
</p>

**Neu in 0.5:** Pochwerk, Unterwerk und Faltwerk überschreiben sich die Kits nicht mehr, sobald alle drei aktualisiert sind
(vorhandene Kits übernimmt der erste Start) · Morph von einem Kit zum anderen · Editor mit Rückgängig, A/B-Vergleich, Würfel und
Oszilloskop. Editor und Firmware aus demselben Release benutzen.

**Neu in 0.4:** neuer Name „Faltwerk“ (in der DAW einmal neu auswählen, Kits bleiben gültig) · Logo beim Einschalten ·
Drive, Chorus, Delay und Hall, auch über die Patchbay · Editor deutsch und englisch, mit Lastanzeige.

Drittes Projekt nach [Pochwerk](https://github.com/fdodu47-beep/fm-1-pochwerk) und
[Unterwerk](https://github.com/fdodu47-beep/fm-1-unterwerk), auf derselben Grundlage:
[Dinghy](https://github.com/zvenson/dinghy) (zvenson) mit der Plattform von
[Felucca](https://github.com/hugelton/Felucca) (Leo Kuroshita, Hügelton Instruments) in der Form von
[SLOOP](https://github.com/isod89/sloop-fm1) (isod89).

## Anhören

Direkt aus der Firmware gerechnet, wie der FM-1 sie über USB ausgibt, in Stereo und mit seinen eigenen Effekten (`python3 tools/faltwerk_demos.py`):

| Demo | Was zu hören ist |
| --- | --- |
| [Bongo](docs/demos/01-bongo.mp3) | Kit 1: der Pulser schlägt das Low Pass Gate an, dann mehr TIMBRE, Hall, ein längeres RESPONSE und Delay |
| [Wavefolder](docs/demos/02-wavefolder.mp3) | Kit 26 FOLD ACID: TIMBRE faltet die Welle auf und wieder zu, dazwischen SYMMETRY; Drive, Delay und Hall |
| [Lead](docs/demos/03-lead.mp3) | Kit 48 FOLD LEAD, über Noten gespielt, mit Chorus, Delay und Hall |
| [Glocken](docs/demos/04-bells.mp3) | GAMELAN, TUBULAR, CHIMES, GLASS |
| [Trommeln](docs/demos/05-drums.mp3) | DEEP KICK, CONGA, LOG DRUM, TABLA, RANDOM BONGOS, METAL HAT, SLIT DRUM |
| [Bässe](docs/demos/06-bass.mp3) | FOLDED BASS, FM BASS, RUBBER BASS, OCTAVE BASS, SQUARE BASS |
| [Gezupft](docs/demos/07-plucks.mp3) | KALIMBA, MARIMBA, PENTA PLUCK, HARP, KOTO |
| [Spielt von selbst](docs/demos/08-self-playing.mp3) | Kit 57 SELF PLAYING: Zufall steuert Tonhöhe, FM, Ausklang und Faltung; Delay und Hall |
| [Drone](docs/demos/09-drone.mp3) | Kit 53 FOLD DRONE: langsam mehr TIMBRE und SYMMETRY, mit Chorus und Hall |
| [Klangeffekte](docs/demos/10-effects.mp3) | WATER DROPS, BIRDS, LASER, ROBOT TALK, CHAOS |
| [Effekt-Rundgang](docs/demos/11-effects-tour.mp3) | Kit 36 PENTA PLUCK: trocken, mit Drive, Chorus, Delay, Hall, am Ende mit allen vier |

## Die Klangerzeugung

| Block | Was es tut |
| --- | --- |
| **Complex Oscillator** | Der Hauptoszillator blendet von Sinus über Dreieck zu Rechteck und läuft in einen **Wavefolder**: TIMBRE verstärkt bis 8-fach und faltet die Welle zurück, SYMMETRY verschiebt die Faltungen. Doppelt überabgetastet. |
| **Modulator** | Sinus, Sägezahn oder Rechteck – im **Verhältnis** zum Hauptoszillator (1/4 … 8/1, für harmonische und glockige Klänge) oder **frei** (1 Hz … 2,5 kHz). Er moduliert Frequenz (FM durch Null), Amplitude (AM) und die Faltung (MOD>TIMBRE). |
| **Low Pass Gate** | 2-Pol-Tiefpass und VCA in einem, geöffnet von einem nachgebildeten Vactrol: öffnet in ~1 ms, schließt träge (RESPONSE 40 ms … 3 s) und unten langsamer. Ein Anschlag (STRIKE) lässt ihn klingen wie eine Trommel. Modi LP, COMBO, VCA; OFFSET, RESONANCE. |
| **Hüllkurve** | Attack, Decay; TRANSIENT, SUSTAIN (hält, solange eine Taste gedrückt ist) oder CYCLE (läuft selbst, als langsamer Oszillator). ENV>LPG und ENV>TIMBRE als feste Wege. |
| **Pulser** | Pulse im Tempo geteilt (1/32 … 1/1, auch Triolen): jeder schlägt das Gate an, startet die Hüllkurve, schaltet den Sequencer weiter und zieht einen neuen Zufallswert. |
| **Sequencer** | Fünf Schritte (−64 … +63), Länge 1–5. |
| **Zufall** | Ein gestufter Wert (neu bei jedem Puls) und ein glatter, der ihm nachgleitet. |
| **Patchbay** | Bis zu 8 Kabel von 9 Ausgängen (ENVELOPE, PULSE, SEQUENCE, RANDOM, SMOOTH, MOD OSC, KEYS, VELOCITY, LPG) auf 10 Eingänge (PITCH, WAVE, TIMBRE, SYMMETRY, MOD FREQ, FM INDEX, AM DEPTH, LPG, DECAY, RESPONSE) der Stimme oder die 10 der Effekte (DLY FB, TONE, MIX; CHO RATE, DEPTH, MIX; REV SIZE, DAMP, MIX; DRIVE), je mit Abschwächer/Invertierer. Kabel auf PITCH sind auf Halbtöne quantisiert oder frei (OSC, SEL). |

## Bedienung

| Bedienelement | Funktion |
| --- | --- |
| **EDIT · LFO · ENV · ARP** | Seiten OSC · MOD · LPG · ENVELOPE |
| **SEQ · HOME · GLO** | Seiten SEQUENCER · PATCHBAY (noch einmal: MORPH) · GLOBAL (MIDI-Kanal, SYNC AUTO/INTERNAL, Tempo, SPEAKER ON/OFF; REC = Tap-Tempo; SEL zeigt die Rechenlast und Audio-Aussetzer) |
| **FX** | Seite DELAY, noch einmal: CHORUS, REVERB, DRIVE |
| **ALGORITHM** | Blättert durch die Seiten |
| **KNOB 1–4** | Die vier Regler der Seite (schnell drehen = größere Schritte) |
| **SEL** | Schalter der Seite (siehe unten); PATCHBAY: Kabel ziehen |
| **PLAY · REC** | Pulser an/aus · ein Puls von Hand |
| **SELECT** | Schritt (SEQUENCER) oder Kabel (PATCHBAY) |
| **PRESETS · SAVE** | Kit 1–64 (schnell drehen springt) · Kit speichern (im Stopp sofort, sonst beim nächsten Stopp) |
| **OCT− / OCT+** | Oktave der Tasten |
| **MASTER** | Lautstärke von Lautsprecher und Kopfhörer; USB-Audio läuft immer mit vollem Pegel |
| **Tasten** | Spielen: Tonhöhe (C4 = keine Transposition), Anschlag und Hüllkurve |

| Seite | K1 | K2 | K3 | K4 | SEL |
| --- | --- | --- | --- | --- | --- |
| OSC | PITCH | WAVE | TIMBRE | SYMMETRY | Patch-Tonhöhe: Halbtöne / frei |
| MOD | MOD FREQ | FM INDEX | AM DEPTH | MOD>TIMBRE | RATIO/FREE × SINE/SAW/SQR |
| LPG | STRIKE | OFFSET | RESPONSE | RESONANCE | LP / COMBO / VCA |
| ENVELOPE | ATTACK | DECAY | ENV>LPG | ENV>TIMBRE | TRANSIENT / SUSTAIN / CYCLE |
| SEQUENCER | TEMPO | PULSE (Teiler) | STEP (Wert) | LENGTH | – |
| PATCHBAY | Ausgang | Eingang | Menge ± | Kabel 1–8 | Kabel ziehen |
| DELAY | TIME (1/32 … 1/4) | FEEDBACK | TONE | MIX (0 = aus) | PING PONG / MONO |
| CHORUS | RATE | DEPTH | MIX (0 = aus) | – | – |
| REVERB | SIZE | DAMPING | MIX (0 = aus) | – | – |
| DRIVE | DRIVE (0 = aus, bis +31 dB) | – | – | – | – |
| MORPH | Ziel-Kit | MORPH | – | – | – |

**Morph** (HOME, bis MORPH erscheint): K1 wählt ein Ziel-Kit, K2 führt das aktuelle Kit stufenlos dorthin. Zahlen gleiten,
Schalter springen in der Mitte, die Schritte wechseln einer nach dem anderen. Wer unterwegs einen anderen Regler dreht, macht
den Stand zum neuen Ausgangspunkt. SAVE speichert, was gerade zu hören ist.

**Effekte:** Hinter der Stimme liegen eine Bandsättigung (DRIVE), ein Stereo-Chorus, ein Delay im Tempo des Pulsers oder
der MIDI-Clock (T = Triole, Punkt = punktiert) und ein Hall (Freeverb), dieselben wie im Pochwerk. Chorus, Delay und Hall
sind nach dem Vorbild von [MES](https://github.com/fdodu47-beep/MES-ESP32). Sie gehören zum Kit und sind in allen
Werks-Kits aus: MIX aufdrehen. Zeiten, die länger als der Speicher wären (1,49 s, bei PING PONG 0,74 s), werden halbiert.
SAVE blendet Echo und Hall aus, sobald der Pulser steht. Firmware bis 0.3 liest die Kits weiter, spielt sie aber ohne Effekte.
Über die Patchbay lassen sich die Regler modulieren, zum Beispiel SMOOTH → CHO DEPTH, RANDOM → DLY FB oder SEQUENCE → REV MIX.

**Der Bildschirm** zeigt die Regler in großer Schrift, darunter den Schalter der Seite. Auf OSC steht eine Periode des
Hauptoszillators, wie der Wavefolder sie formt, auf SEQUENCER stehen die fünf Schritte. Der Streifen ganz unten zeigt auf
jeder Seite den laufenden Schritt und rechts den Pegel des Vactrols.

**MIDI (USB und TRS):** Noten mit Velocity (Ausgang VELOCITY in der Patchbay), Pitch Bend, CC 7; eine MIDI-Clock fährt
den Pulser.

**MIDI-CCs:** 14–31 und 85–88 sind die 22 Parameter, dazu 74 TIMBRE und 71 RESONANCE; Schalter teilen 0–127 gleichmäßig
unter ihren Stellungen auf.

| CC | | CC | | CC | |
| --- | --- | --- | --- | --- | --- |
| 14 | PITCH | 22 | STRIKE | 30 | Modulator (RATIO/FREE, Welle) |
| 15 | WAVE | 23 | OFFSET | 31 | GATE (LP, COMBO, VCA) |
| 16, 74 | TIMBRE | 24 | RESPONSE | 85 | ENVELOPE (Modus) |
| 17 | SYMMETRY | 25, 71 | RESONANCE | 86 | PULSE (Teiler) |
| 18 | MOD FREQ | 26 | ATTACK | 87 | LENGTH |
| 19 | FM INDEX | 27 | DECAY | 88 | Patch-Tonhöhe frei / Halbtöne |
| 20 | AM DEPTH | 28 | ENV>LPG | 102–106 | Schritte 1–5 (64 = 0) |
| 21 | MOD>TIMBRE | 29 | ENV>TIMBRE | | |

Effekte: 75 DELAY TIME, 76 FEEDBACK, 77 TONE, 78 PING PONG, 94 DELAY MIX; 79 CHORUS RATE, 95 DEPTH, 93 CHORUS MIX;
12 REVERB SIZE, 13 DAMPING, 91 REVERB MIX; 92 DRIVE. 9 MORPH.

**Kits:** 1 BONGO · 2 WEST LEAD · 3 FOLDED BASS · 4 GAMELAN · 5 UNCERTAINTY · 6 CYCLE DRONE · 7 BELL FM · 8 AM SWARM ·
9 DEEP KICK · 10 WOOD KICK · 11 CONGA · 12 WOODBLOCK · 13 CLAVE · 14 TOM RUN · 15 LOG DRUM · 16 TIN DRUM · 17 COWBELL
· 18 METAL HAT · 19 FM SNARE · 20 TABLA · 21 BONGO TRIPLET · 22 RANDOM BONGOS · 23 RATTLE · 24 SLIT DRUM · 25 SUB
PLUCK · 26 FOLD ACID · 27 RUBBER BASS · 28 FM BASS · 29 GROWL · 30 OCTAVE BASS · 31 SQUARE BASS · 32 DUB BASS · 33
KALIMBA · 34 MARIMBA · 35 MUSIC BOX · 36 PENTA PLUCK · 37 MINOR ARP · 38 HARP · 39 GLASS · 40 KOTO · 41 TEMPLE BELL ·
42 TUBULAR · 43 GONG · 44 TOY PIANO · 45 CHIMES · 46 BROKEN BELL · 47 SINE LEAD · 48 FOLD LEAD · 49 VIBRATO LEAD · 50
REED · 51 BRASS FOLD · 52 ORGAN · 53 FOLD DRONE · 54 BREATHING · 55 THROAT · 56 DEEP SEA · 57 SELF PLAYING · 58 RANDOM
WALK · 59 WATER DROPS · 60 BIRDS · 61 LASER · 62 RADIO · 63 ROBOT TALK · 64 CHAOS.

Trommeln, Bässe und Gezupftes laufen mit PLAY, die Leads (2, 47–52) sind zum Spielen auf den Tasten gedacht, die Drones
(6, 53–56) klingen von selbst. Ein gespeichertes Kit ersetzt das Werks-Kit auf seinem Platz. Klingt beim Speichern noch
etwas, blendet der FM-1 den Ton dafür kurz aus. Der Arbeitsstand wird 2 s nach der letzten Änderung gesichert, sobald der
Pulser steht und nichts klingt.

**Beim Wechsel der Firmware** behalten Pochwerk, Unterwerk und Faltwerk ihre Kits: Jeder Synth hat seinen eigenen Platz im
Flash. Bis Pochwerk 0.6, Unterwerk 0.5 und Faltwerk 0.4 teilten sie sich einen. Was dort von Faltwerk liegt, übernimmt die
neue Version beim ersten Start; die Kits der anderen bleiben für diese liegen. Damit nichts mehr überschrieben wird, alle drei
aktualisieren. Eine ältere Version sieht Kits nicht, die danach gespeichert wurden. Andere FM-1-Firmwares und die
Original-Firmware können den Platz überschreiben: eigene Kits vorher im Editor als Datei sichern.

## Am PC bearbeiten

![Der Editor: Regler, Sequencer, Patchbay und Kits auf einer Seite](docs/web-editor.png)

`faltwerk-editor.html` (an jedem Release, oder `sh web/build.sh`) in Chrome oder Edge am Computer öffnen, den FM-1 per USB
anschließen, **FM-1 verbinden** drücken und dem Browser MIDI erlauben. Alle Regler, die fünf Schritte, die Patchbay und
die Kits liegen auf einer Seite; was am FM-1 gedreht wird, erscheint dort, und umgekehrt. Kits lassen sich als Datei
sichern und wieder laden. Oben stehen Rechenlast, Spitze und
Audio-Aussetzer des FM-1, daneben die Version der Firmware; rechts lässt sich die Seite auf Englisch umstellen. **Ohne FM-1 ausprobieren** startet dieselbe Firmware simuliert in der Seite.

**Werkzeuge im Editor:** Rückgängig und Wiederholen (Strg+Z, Strg+Umschalt+Z), A/B-Vergleich zweier Fassungen, Würfel für
Klang, Kabel und Effekte in drei Stärken (das Kabel SEQUENCE → PITCH bleibt stecken), Morph und ein Oszilloskop. Editor und Firmware aus demselben
Release benutzen.

Braucht die Firmware ab Version 0.2. Unter Windows kann oft nur ein Programm den FM-1 per MIDI benutzen: DAW und
FM-1 Mirror schließen, wenn die Seite ihn nicht erreicht. Am Computer heißt der FM-1 jetzt „Faltwerk FM-1“.

## Im Browser ausprobieren

![Der Browser-Emulator: Panel mit Bildschirm, Encodern, Knöpfen und Tasten](docs/web-emulator.png)

```sh
sh web/build.sh            # -> build/web/index.html: im Browser öffnen
```

## Installieren

```sh
pip3 install mido python-rtmidi
python3 tools/fm1_install.py faltwerk.fwsc
```

Zurück mit dem [FM-1 Firmware Hub](https://thefirmwarehub.com). **Notausgang:** OCT− beim Einschalten gedrückt
halten startet den USB-Rescue.

## Bauen

Wie Pochwerk: `./build.sh` mit JieLis Toolchain und dem AC79-SDK, oder der GitHub-Workflow
(`.github/workflows/release.yml`; ein manueller Lauf legt `faltwerk.fwsc`, `faltwerk-web.html` und `faltwerk-editor.html` in den Entwurf „dev-build“).
Ohne FM-1: `tests/run_host.sh tests/scripts/faltwerk.txt`. Tabellen neu: `python3 tools/faltwerk_tables.py`, Schrift: `python3 tools/faltwerk_font.py`.

| Datei | Inhalt |
| --- | --- |
| `firmware/src/faltwerk.c` | Die ganze Firmware: Klang, Pulser, Sequencer, Patchbay, Panel, Bildschirm |
| `firmware/src/faltwerk_tables.h` | Frequenz-, Filter-, Hüllkurven- und Vactrol-Tabellen (aus `tools/faltwerk_tables.py`) |
| `web/` | Der Browser-Emulator und der Editor (`editor.html`) |
| `firmware/src/kit_morph.h`, `kit_scope.h` | Der Morph, das Oszilloskop des Editors |
| `firmware/src/faltwerk_edit.h`, `kit_edit.h` | Was der Editor sieht und setzt, die MIDI-CCs; sein SysEx-Protokoll |
| `firmware/src/platform.c`, `kit_*.h`, `hal/` | Die Plattform aus Dinghy/Felucca/SLOOP |

Paket-Identität `FM-1_96N`. Vor einer Aufnahme in den Firmware Hub prüfen, dass `96N` dort frei ist.

M-UPGRADE nimmt keine Datei an, deren Nummer schon auf dem Gerät läuft. Testbuilds aus dem Workflow bekommen deshalb
reihum 966 bis 969 (`--test-build`), lokale Builds ohne Angabe bleiben bei 960.

## Lizenz

GPL-3.0-only. Herkunft und Rechte der Teile: [LICENSING.md](LICENSING.md).
