# ALPHA D-VERX

**De-riverbero in tempo reale per dialoghi e voci cantate** — VST3 / AU / Standalone per Windows e macOS.

![Alpha D-VERX](docs/screenshot.png)

Alpha D-VERX rimuove la stanza e il riverbero dalle registrazioni di voce (podcast, interviste video,
dialoghi per il cinema, voci registrate in ambienti non trattati) con un flusso di lavoro simile a quello
dei de-reverb "Pro" commerciali: una manopola principale, sei bande regolabili fino al 200 %,
solo / delta / bypass per banda, controllo della coda, delle prime riflessioni e della presenza.

Funziona in **FL Studio**, Ableton Live, Cubase, Studio One, Reaper, Bitwig, Logic Pro (AU),
**DaVinci Resolve / Fairlight**, Premiere Pro, Audition, Final Cut Pro (AU) e in qualsiasi host VST3/AU.

---

## Download

Ogni push su `main` compila automaticamente il plug-in con GitHub Actions:

1. Vai nella scheda **Actions** del repository → ultima esecuzione di *Build Alpha D-VERX*.
2. In fondo alla pagina, sezione **Artifacts**, scarica `Alpha-D-VERX-Windows` o `Alpha-D-VERX-macOS`.
3. Dentro lo zip trovi il plug-in, lo standalone e lo script di installazione.

Per pubblicare una release con i file scaricabili: crea un tag `v1.0.0` e fai push
(`git tag v1.0.0 && git push origin v1.0.0`). La release appare nella pagina *Releases*.

## Installazione

| Sistema | Formato | Cartella |
|---|---|---|
| Windows | VST3 | `C:\Program Files\Common Files\VST3\` |
| macOS | VST3 | `~/Library/Audio/Plug-Ins/VST3/` |
| macOS | AU | `~/Library/Audio/Plug-Ins/Components/` |

Oppure usa gli script inclusi: `install-windows.bat` / `install-macos.command`.

- **FL Studio**: *Options → Manage plugins → Find more plugins*, poi inserisci "Alpha D-VERX" nello slot del Mixer della traccia voce.
- **DaVinci Resolve**: riavvia Resolve; il plug-in compare tra gli effetti audio di Fairlight (trascinalo sulla clip o sulla traccia).

---

## Controlli

| Sezione | Controllo | Funzione |
|---|---|---|
| **DE-REVERB** | Manopola principale (0–100) | Quantità di riverbero rimosso |
| | DIALOG / VOCAL | Profilo per parlato o per voce cantata (più morbido sulle armoniche) |
| **ROOM METER** | VU | Riduzione applicata in tempo reale |
| | EARLY | Quanto vicino al suono diretto arriva la soppressione (prime riflessioni) |
| | TAIL | Smoothing della coda: valori alti = coda più naturale e morbida |
| | PRESENCE | Restituisce l'"aria" della voce (2–8 kHz) dopo il de-riverbero |
| **DECAY CIRCUITRY** | AUTO / MANUAL | Stima automatica del tempo di riverbero (T60) o impostazione manuale |
| | Display T60 | Tempo di decadimento della stanza rilevato |
| | DECAY TIME | T60 manuale (0.1–5 s) |
| **BAND MATRIX** | Analizzatore | Ingresso, stima del riverbero e uscita; trascina i marcatori per spostare le bande (doppio clic = reset) |
| | STRENGTH (×6) | Forza del de-riverbero per banda, 0–200 % |
| | SOLO / DELTA / BYP | Ascolta solo la banda / ascolta solo il riverbero tolto / escludi la banda |
| **OUTPUT** | VOICE / REVERB | Ascolta la voce pulita o solo il riverbero rimosso (delta) |
| | LINK | Elaborazione stereo collegata (immagine stabile) |
| | BYPASS | Bypass con compensazione della latenza (nessun salto di fase) |
| Barra in alto | IN / OUT | Guadagno di ingresso e uscita ±24 dB, con meter |

Preset di fabbrica: Default, Dialogue Light/Strong, Podcast, Video Interview, Large Hall Rescue,
Vocal Natural/Dry Booth, Tame Low & High Tails, Ambience Keeper.

## Come funziona

Il motore lavora nel dominio STFT (FFT da ~43 ms, overlap 75 %, finestre sqrt-Hann):

1. **Modello statistico della stanza** (Lebart/Habets): lo spettro del riverbero tardivo al frame *n*
   viene predetto dallo spettro di *N<sub>e</sub>* frame prima, attenuato secondo il decadimento esponenziale
   della stanza: `λ(k,n) = 10^(−6·t_e / T60(k)) · S(k, n−N_e)`.
2. **Stima cieca del T60** per ottava: misura le pendenze di decadimento libero dopo la fine di sillabe e
   frasi (regressione lineare con controllo di linearità), con percentile robusto.
3. **Guadagno di Wiener "decision-directed"** per bin, pesato dalle 6 bande, con smoothing in frequenza
   (meno "musical noise") e rilascio temporale controllato da TAIL.
4. Ricostruzione overlap-add perfetta: con De-Reverb a 0 l'uscita è identica all'ingresso (testato > 130 dB SNR).

Latenza: 2048 campioni a 44.1/48 kHz (4096 a 88.2/96 kHz, 8192 a 176.4/192 kHz), riportata all'host
per la compensazione automatica (PDC).

> **Nota onesta:** i prodotti commerciali come Clarity Vx DeReverb Pro usano reti neurali addestrate su
> grandi dataset. Alpha D-VERX usa invece DSP classico (nessun modello AI da scaricare, CPU bassissima,
> zero dipendenze). Su riverberi da stanza/ufficio/sala piccola-media il risultato è molto efficace; sui
> riverberi estremi (chiese, cattedrali) una rete neurale resta più trasparente.

---

## Compilare dal codice

Requisiti: CMake ≥ 3.22 e un compilatore C++17 (Visual Studio 2022 o più recente su Windows, Xcode su macOS).
JUCE 8 viene scaricato automaticamente.

```bash
# Windows
cmake -S . -B build -A x64          # usa la versione di Visual Studio installata
cmake --build build --config Release

# macOS (Universal)
cmake -S . -B build -G Xcode
cmake --build build --config Release
```

I file compilati sono in `build/AlphaDVerx_artefacts/Release/`.

Test DSP offline (trasparenza, riduzione del riverbero, stima T60 a 44.1/48/96/192 kHz):

```bash
cmake -S . -B build-test -DCMAKE_BUILD_TYPE=Release -DALPHA_BUILD_PLUGIN=OFF -DALPHA_BUILD_TESTS=ON
cmake --build build-test
./build-test/AlphaDVerxTest_artefacts/Release/AlphaDVerxTest
```

## Struttura

```
Source/
  DSP/DereverbEngine.*      motore di de-riverbero (STFT, stima T60, bande)
  PluginProcessor.*         AudioProcessor JUCE, parametri, bypass, preset, stato
  Parameters.h / Presets.h  parametri automatizzabili e preset di fabbrica
  PluginEditor.*            interfaccia (1000×680, ridimensionabile 60–200 %)
  GUI/                      LookAndFeel verde/nero, VU, CRT, display a 7 segmenti, terminale
tests/EngineTest.cpp        test offline del motore
installer/                  script e istruzioni di installazione
.github/workflows/build.yml build Windows/macOS + pluginval + auval + release
```

## Licenza

Il codice usa il framework [JUCE 8](https://juce.com), distribuito sotto AGPLv3 oppure licenza commerciale
JUCE (gratuita "Starter" fino a 50k$ di fatturato). Se distribuisci il plug-in pubblicamente devi rispettare
una delle due. Il formato VST3 è un marchio di Steinberg Media Technologies GmbH.
"Clarity Vx" e "Waves" sono marchi dei rispettivi proprietari: Alpha D-VERX è un progetto indipendente e non
contiene codice né asset di terzi.
