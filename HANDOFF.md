# BRUMMBAER - Stand 28.12.2026

Erste Testversion (PR mit `test` + `hold`, baut nur Windows). Noch kein Release, keine Homepage-Karte.

## Entscheidungen
- E-Bass, drei Modi: VINTAGE (Burns-Bass der Sechziger als Vorbild), MODERN, OFFWORLD (Blade-Runner-Stimmung). In allen: Saitendaempfer wie das Gadget
  "BassMute", stufenlos mit Rasten OFF / LIGHT / HEAVY, Filz oder Schwamm.
- Name BRUMMBAER (im Text mit Umlaut). Marke noch nicht in den Registern geprueft (DPMA, EUIPO): vor dem Release.
- Klangquelle: komplett berechnet. Die Referenzaufnahme ist ein fremdes Video-Demo: nur Messvorlage, nie ins Repo.
- Oberflaeche: ruhige einteilige Form in Petrol, Hals nach rechts, Stadt bei Nacht. Abgelehnt: Panzerplatten/Rot ("zu verrueckt"). Regler nie nah am Rand
  (mindestens ein Knopfdurchmesser Luft). Eigene Form, keine Kopie der gezeigten Gitarren.

## Wo was steht
- `dsp/wire.h` Saite (64 Teiltoene, 2 Ebenen, Finger, Tonabnehmer, Daempfer), Klangkurve je Modus in `db()`; `dsp/board.h` Kompressor, DRIVE, Band, Hall, Synth;
  `dsp/player.h` Saitenwahl, LEGATO/SLIDE, tiefe Tasten (MIDI 12-14 Daempfer, 16 SLIDE, 17 tote Note).
- `tools/design/scene.py` (Blender, `pip install bpy shapely opencv-python-headless`): `python3 city.py`, dann `scene.py 2250 44 ZIEL.png dark|lit|slider`
  -> `res/gui/dark.jpg`, `lit.jpg`, `lever.png`; schreibt `src/Places.h`.

## Bauen und testen
- `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBB_TOOLS=ON -DBB_FORMATS=VST3`, `cmake --build build --target bb_test`, `xvfb-run -a .../bb_test shots`.

## Lehren
- Keine Datei `string.h` / `strings.h` in `dsp/`: verdeckt die Systemdatei.

## Naechste Schritte
1. Urteil zum Klang der Testversion (Anschlag, Ausklang, Uebergaenge, Daempfer, OFFWORLD), danach nachstimmen.
2. Marke pruefen, unabhaengige Endpruefung, Standard-Test, Homepage-Karte, Manual, Release-Freigabe.
