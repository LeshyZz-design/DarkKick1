# DarkKick – Uptempo Horror Kick Generator (VST3)

MIDI-Instrument für FL Studio (Windows, VST3). Ein Kick pro Note, Note-Off wird ignoriert (One-Shot).

## VST3 bauen (Windows)

### Variante A – ohne Installation (GitHub Actions)
1. Neues GitHub-Repo anlegen, diesen Ordner hochladen (inkl. `.github`).
2. Tab **Actions** -> "Build VST3 (Windows)" läuft automatisch (oder "Run workflow").
3. Artifact **DarkKick-VST3** herunterladen, entpacken.
4. Ordner `DarkKick.vst3` nach `C:\Program Files\Common Files\VST3\` kopieren.

### Variante B – lokal
Voraussetzung: Visual Studio 2022 (Workload "Desktop development with C++"), Git, CMake.
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target DarkKick_VST3
```
Ergebnis: `build\DarkKick_artefacts\Release\VST3\DarkKick.vst3`

## In FL Studio
Options -> Manage plugins -> Find installed plugins (Verify!). Danach: Add -> DarkKick (unter Generators).
Kick per Piano Roll triggern. Mit **Key Track** folgt der Sub-Ton der Note, sonst gilt **End Freq** (+ **Tune**).

## Klangaufbau
- **Start/End Freq, Pitch Decay, Pitch Curve** – Pitch-Drop des Sub-Sinus (Start ~400-700 Hz -> End ~50 Hz)
- **FM Amount/Ratio** – metallischer Attack (FM-Index folgt dem Pitch-Drop)
- **Hold/Decay** – Länge des Kicks; bei Uptempo 400-650 ms
- **Click/Click Tone** – kurzer Rausch-Transient
- **Screech/Freq/Decay** – gleitender, selbstmodulierter Oszillator -> durch die Distortion der "Schrei" im Tail
- **Dissonance** – Tritonus-Layer, erzeugt die fiese Horror-Intermodulation
- **Drive + Dist Type** (Tanh, Hard Clip, Fold, Asym) – 4x oversampled
- **Dark (LP)** – Tiefpass nach der Distortion, **Ceiling** – Hard-Clipper, **Output** – Pegel

Presets: Dark Horror, Rotterdam Rot, Screech Hell, Short Punch.

Tipp: Danach in FL einen EQ/Limiter dahinterhängen und Distortion-Stufen (z.B. Fruity Blood Overdrive) nach Geschmack stapeln.
