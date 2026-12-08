# VALPODELICA · ZENITH FM — Lead Engine v1.0

Un sintetizador FM (VST3 / AU / Standalone) hecho para sacar rápido los leads FM típicos del
hi-tech, psytrance, dark psy, forest, goa, minimal, progressive y techno, con pocas perillas.

## Concepto

Todo el trabajo de diseño FM (algoritmo, ratios inarmónicos, feedback, envolventes, resonancia,
vibrato, unísono) está dentro de **8 MOTORES DE ESTILO**. Tú eliges el estilo y lo moldeas con
6 macros, y le das carácter con 4 perillas + 2 de FX.

| Estilo | Algoritmo | Qué recrea |
|---|---|---|
| **HI-TECH** | Stack 3-op, FB 35 % | zaps, láseres, stabs rápidos (180+ BPM) |
| **PSY** | Stack, vibrato retardado | leads full-on / twisted, mono legato |
| **DARK** | Paralelo, M2 ×√2 (inarmónico), FB alto | leads metálicos y nocturnos |
| **FOREST** | Paralelo, M2 ×e, resonancia alta | gorgoteos orgánicos, squelch |
| **GOA** | Dual carrier + filtro ácido | acid 90s, slides rituales |
| **MINIMAL** | Stack percusivo, sin sustain | blips, clicks, pings dub (poly) |
| **PROG** | Dual carrier, unísono ancho | plucks de cristal, arps melódicos (poly) |
| **TECHNO** | Paralelo, M2 ×π, FB 70 % | stabs industriales, óxido |

## Controles

**CORE (FM MACROS)**
- **TIMBRE**: índice FM, de sinusoide limpia a brillo agresivo (el mod wheel suma aquí).
- **RATIO**: ratio armónico del modulador (×0.5 … ×9).
- **MOTION**: duración de la envolvente de timbre: pluck corto o lead que respira.
- **ZAP**: barrido de pitch al ataque, el "pew" láser.
- **FILTER**: lowpass con envolvente y resonancia que define el estilo.
- **GLIDE**: portamento (en MONO LEGATO da los slides clásicos).

**CHARACTER**: DRIVE (saturación asimétrica) · FOLD (wavefolder) · GRIT (bitcrush/downsample) · WIDTH (unísono estéreo)

**FX RACK**: DELAY (ping-pong 3/16 sincronizado al BPM del DAW) · SPACE (reverb)

**MASTER**: VOLUME + limitador suave · MONO LEGATO / POLY ×8 · vúmetro

**Extras**: 24 presets de fábrica (3 por estilo, también visibles como programas en el DAW),
botón **MUTATE** para variaciones aleatorias dentro del estilo, osciloscopio en tiempo real,
matriz de operadores animada, tooltips en cada control, pitch bend ±2 st, motor con
sobremuestreo 2× para que el FM suene limpio arriba.

Doble clic en cualquier perilla la devuelve a su valor por defecto.

## Compilar

Necesitas CMake ≥ 3.22 y un compilador C++17 (Visual Studio 2022 en Windows, Xcode en macOS).
JUCE 8.0.4 se descarga solo.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

El resultado queda en `build/ZenithFM_artefacts/Release/` (VST3, AU en Mac, Standalone).
Copia el `.vst3` a:
- Windows: `C:\Program Files\Common Files\VST3\`
- macOS: `~/Library/Audio/Plug-Ins/VST3/` (y el `.component` en `~/Library/Audio/Plug-Ins/Components/`)

**Sin compilar en tu máquina:** sube esta carpeta a un repositorio de GitHub. El workflow
`.github/workflows/build.yml` compila Windows, macOS (universal) y Linux, y deja los
plugins listos en la pestaña *Actions → Artifacts*.

> En macOS los builds sin firmar pueden necesitar `xattr -cr "Valpodelica Zenith FM.vst3"`.

## Estructura

```
Source/Styles.h          8 motores de estilo + 24 presets (edítalos aquí)
Source/Engine.h          DSP: voces FM, envolventes, SVF, delay, grit
Source/PluginProcessor.* parámetros, MIDI, cadena de FX, presets
Source/PluginEditor.*    interfaz HUD neón (LookAndFeel, scope, matriz)
Tests/RenderTest.cpp     arnés: renderiza los presets a WAV y captura la UI
```
