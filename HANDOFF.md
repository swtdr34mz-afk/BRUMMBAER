# BRUMMBAER - Stand 31.12.2026

1.5 (MONO und LATCH, Nutzerwunsch) am 31.12.2026 freigegeben. Release, Karte, Manual-Seite und Discord-Post gehen von selbst raus.

## Entscheidungen
- E-Bass, drei Modi: VINTAGE (Burns-Bass der Sechziger als Vorbild), MODERN, OFFWORLD (Blade-Runner-Stimmung). In allen: Saitendaempfer wie das Gadget
  "BassMute", stufenlos mit Rasten OFF / LIGHT / HEAVY, Filz oder Schwamm.
- Name BRUMMBAER (im Text mit Umlaut). Marke am 28.12.2026 im DPMAregister geprueft (DE, EU, IR): ein
  Treffer, Haribo, nur Klasse 30 (Suesswaren); nichts fuer Musik oder Software.
- Klangquelle: komplett berechnet. Die Referenzaufnahme ist ein fremdes Video-Demo: nur Messvorlage, nie ins Repo.
- Oberflaeche: ruhige einteilige Form in Petrol, Hals nach rechts, Stadt bei Nacht. Abgelehnt: Panzerplatten/Rot ("zu verrueckt"). Regler nie nah am Rand
  (mindestens ein Knopfdurchmesser Luft). Eigene Form, keine Kopie der gezeigten Gitarren.

## Wo was steht
- `dsp/wire.h` Saite (64 Teiltoene, 2 Ebenen, Finger, Tonabnehmer, Daempfer), Klangkurve je Modus in `db()`; `dsp/board.h` Kompressor, DRIVE, Band, Hall, Synth;
  `dsp/player.h` Saitenwahl, LEGATO/SLIDE, tiefe Tasten (MIDI 12-14 Daempfer, 16 SLIDE, 17 tote Note, 19 OCTAVE).
- PICK: `edge` in `wire.h` (schmal, naeher am Steg, sofort los; `weight()` gibt unten Gewicht und nimmt das Quaeken bei 700-2000 Hz weg, Wunsch: bassig). OCTAVE: `begin/jump/time` in `player.h`; der Schlag kommt aus `beat`, das Plugin setzt es je Block aus der DAW. Die Hand (Kraft, Laenge, Timing, abgewuergte Toene) steckt in `jump()`; Wunsch: wie ein Punk-Bassist, nie wie MIDI.
- LATCH: `on/off` in `player.h` merken sich je Taste UP/DOWN/LATCHED/STOPPED, `down/lift` spielen. Gleiche Taste nochmal: neu gezupft (Basslinien wiederholen Toene), nur bei OCTAVE Stopp. MONO: in `down()`.
- Vibrato durch Druecken (Aftertouch, Nutzerwunsch Osmose): `Rock`, `press/pd/pdTo`, `pressAt`, `rock()` in `player.h`; mit MPE nur die eigene Saite, ohne alle (Kanal 1). Am 2.1.2027 freigegeben. Auf einem echten Osmose noch nicht geprueft. Texte zu MPE im Manual (Homepage) ziehen per PR mit Label after-release mit.
- Lampen: zwei Reihen zu vier in festen Spalten (`Panel`), neue Parameter immer ans Ende der Liste.
- `tools/design/scene.py` (Blender, `pip install bpy shapely opencv-python-headless`): `python3 city.py`, dann `scene.py 2250 44 ZIEL.png dark|lit|slider`
  -> `res/gui/dark.jpg`, `lit.jpg`, `lever.png`; schreibt `src/Places.h`.

## Bauen und testen
- `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBB_TOOLS=ON -DBB_FORMATS=VST3`, `cmake --build build --target bb_test`, `xvfb-run -a .../bb_test shots`.

## Lehren
- Keine Datei `string.h` / `strings.h` in `dsp/`: verdeckt die Systemdatei.

- Wer beim Ausschalten nicht mehr rechnet (Hall, DRIVE), muss seinen Rest loeschen, sonst klingt er Minuten spaeter weiter (Test "no old hall").
- Nur ein Ausschnitt neu rendern: `scene.py 2250 64 ZIEL.png dark x0,y0,x1,y1`; `panel`, `play`, `welcome` usw. kommen aus `bb_test shots` (`play.png` ist das Kartenbild).

- Sticker auf dem Horn: `tools/design/sticker.py` -> `sticker.png`, aufgeklebt in `scene.py` (`sticker(...)`, Lage steht in beiden Dateien gleich). Er steckt unter dem Tonabnehmer, dort echte Kantenspuren. Abgelehnt: aufgedruckte Schablonenschrift ("nicht cyberpunk").

## Naechste Schritte
1. Rueckmeldungen der User zu MONO, LATCH, PICK, OCTAVE, MODERN, OFFWORLD und dem Daempfer.

## MPE schaltet sich selbst ein (2.1.2027)
- `src/MpeEar.h` merkt, dass ein MPE-Keyboard spielt (zwei Finger auf eigenen Kanaelen 2 bis 16 mit eigenem Bend, ein dritter Kanal nacheinander, oder RPN 6), `mpeFound()` gibt jedem gehaltenen Ton seinen Kanal. Anlass: Osmose, Lampe aus, Punkt blieb stehen.
- Von Hand ausgeschaltet bleibt aus (`mpeEar` im Projekt). Projekte von vorher bleiben, wie sie waren. Ein normales Keyboard auf irgendeinem Kanal loest nichts aus. Test: `tools/mpe_ear_test.h`, gleich in LUFTGITARRE, BRUMMBAER, MOLLOCH.
