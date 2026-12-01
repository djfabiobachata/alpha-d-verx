# ALPHA D-VERX

**[🇮🇹 Italiano](#italiano)** · **[🇬🇧 English](#english)**

![Alpha D-VERX](docs/screenshot.png)

---

<a id="italiano"></a>
## 🇮🇹 Italiano

**De-riverbero in tempo reale per dialoghi e voci cantate** — VST3 / AU / Standalone per Windows e macOS.

Alpha D-VERX rimuove la stanza e il riverbero dalle registrazioni di voce (podcast, interviste video,
dialoghi per il cinema, voci registrate in ambienti non trattati) con un flusso di lavoro simile a quello
dei de-reverb "Pro" commerciali: una manopola principale, sei bande regolabili fino al 200 %,
solo / delta / bypass per banda, controllo della coda, delle prime riflessioni e della presenza.

Funziona in **FL Studio**, Ableton Live, Cubase, Studio One, Reaper, Bitwig, Logic Pro (AU),
**DaVinci Resolve / Fairlight**, Premiere Pro, Audition, Final Cut Pro (AU) e in qualsiasi host VST3/AU.

---

### Download

Ogni push su `main` compila automaticamente il plug-in con GitHub Actions:

1. Vai nella scheda **Actions** del repository → ultima esecuzione di *Build Alpha D-VERX*.
2. In fondo alla pagina, sezione **Artifacts**, scarica `Alpha-D-VERX-Windows` o `Alpha-D-VERX-macOS`.
3. Dentro lo zip trovi il plug-in, lo standalone e lo script di installazione.

Le versioni stabili sono nella pagina **Releases** del repository. Quando la versione in
`CMakeLists.txt` cambia (es. `1.1.0` → `1.2.0`) e arriva su `main`, GitHub Actions compila,
valida e pubblica automaticamente la nuova release con gli zip per Windows e macOS.

### Installazione

| Sistema | Formato | Cartella |
|---|---|---|
| Windows | VST3 | `C:\Program Files\Common Files\VST3\` |
| macOS | VST3 | `~/Library/Audio/Plug-Ins/VST3/` |
| macOS | AU | `~/Library/Audio/Plug-Ins/Components/` |

Oppure usa gli script inclusi: `install-windows.bat` / `install-macos.command`.

- **FL Studio**: *Options → Manage plugins → Find more plugins*, poi inserisci "Alpha D-VERX" nello slot del Mixer della traccia voce.
- **DaVinci Resolve**: riavvia Resolve; il plug-in compare tra gli effetti audio di Fairlight (trascinalo sulla clip o sulla traccia).

#### macOS: avviso "non può essere aperto / sviluppatore non verificato"

Il plug-in non è notarizzato da Apple (serve un account Apple Developer a pagamento), quindi macOS
blocca i file scaricati da internet. Non è un problema del plug-in. Due modi per sbloccarlo:

**Terminale (un comando):** decomprimi lo zip in Download, apri *Terminale* e incolla:

```bash
xattr -cr ~/Downloads/Alpha-D-VERX-macOS && bash ~/Downloads/Alpha-D-VERX-macOS/install-macos.command
```

**Senza Terminale:** doppio clic su `install-macos.command` → premi *Fine* → *Impostazioni di Sistema →
Privacy e sicurezza* → in fondo premi **Apri comunque** → password → *Apri*.

Su Windows l'avviso equivalente è "Windows ha protetto il PC": *Ulteriori informazioni → Esegui comunque*.

---

### Controlli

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

### Come funziona

Il motore lavora nel dominio STFT (FFT da ~43 ms, overlap 75 %, finestre sqrt-Hann) in due stadi:

1. **Stima del riverbero (stadio 1)** — modello statistico generalizzato di Habets: lo spettro del
   riverbero viene seguito in modo ricorsivo e pesato per il rapporto diretto/riverbero, così la voce
   ripresa da vicino non viene scambiata per riverbero (EARLY regola quanto il modello è "aggressivo").
   Il riverbero tardivo è la previsione ritardata e attenuata secondo il decadimento della stanza.
2. **Stima cieca del T60** per ottava: misura le pendenze di decadimento libero dopo la fine di sillabe e
   frasi (regressione lineare con controllo di linearità), con percentile robusto.
3. **Guadagno (stadio 2)** — Wiener "decision-directed" per bin, pesato dalle 6 bande, con:
   - sottrazione extra solo dove il bin è dominato dal riverbero (stile Berouti), la voce resta intatta;
   - **protezione dei transienti**: il riverbero è "liscio", quindi un aumento improvviso di energia è
     voce diretta (consonanti, attacchi) e non viene attenuato;
   - **filtro anti musical-noise** (Esch & Vary): nei frame di sola coda i "fischietti" isolati vengono
     livellati con i vicini, nei frame con voce la risoluzione resta piena;
   - **rilascio adattivo**: alla fine di una frase il guadagno scende in fretta (via la parte più forte
     della coda), mentre la voce è presente resta morbido (TAIL).
4. Ricostruzione overlap-add perfetta: con De-Reverb a 0 l'uscita è identica all'ingresso (testato > 130 dB SNR).

#### Misure (benchmark incluso, `AlphaDVerxBenchmark`)

Voce sintetica con riverbero reale simulato, T60 0.4/0.8/1.5 s, microfono vicino/medio/lontano, De-Reverb 100:

| Versione | Miglioramento SDR | Miglioramento LSD | Riduzione coda tra le frasi |
|---|---|---|---|
| 1.0 | +1.18 dB | +1.90 dB | −8.6 dB |
| **1.1** | **+1.27 dB** | **+1.92 dB** | **−11.0 dB** |

Nel test di regressione (pause più lunghe tra le sillabe) la coda passa da −11…−18 dB (1.0) a
−18…−32 dB (1.1), con la voce invariata.

Latenza: 2560 campioni a 44.1/48 kHz (5120 a 88.2/96 kHz, 10240 a 176.4/192 kHz), riportata all'host
per la compensazione automatica (PDC). È una finestra FFT più un "hop": quell'hop in più permette di
distribuire il lavoro di ogni frame sui blocchi audio successivi, così anche con buffer piccolissimi
(64 campioni) nessun blocco ha picchi di CPU.

#### Prestazioni (1.1.2)

- **Interfaccia:** sfondo e parti statiche in cache alla risoluzione reale dello schermo (copia 1:1,
  niente ridimensionamento a ogni frame), un solo timer a 30 Hz invece di sei, ogni elemento viene
  ridisegnato solo se cambia, rendering Metal su macOS per non ridisegnare l'intera finestra, nessuna
  animazione quando la finestra è chiusa o nascosta.
- **Audio:** circa 1,5–3,5 % di un core; il blocco peggiore con buffer da 64 campioni a 96 kHz è sceso
  da ~450–680 µs (quasi tutto il tempo disponibile) a ~70–90 µs.

> **Nota onesta:** i prodotti commerciali come Clarity Vx DeReverb Pro usano reti neurali addestrate su
> grandi dataset. Alpha D-VERX usa invece DSP classico (nessun modello AI da scaricare, CPU bassissima,
> zero dipendenze). Su riverberi da stanza/ufficio/sala piccola-media il risultato è molto efficace; sui
> riverberi estremi (chiese, cattedrali) una rete neurale resta più trasparente.

---

### Compilare dal codice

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

Test DSP offline (trasparenza, riduzione del riverbero, stima T60 a 44.1/48/96/192 kHz) e benchmark:

```bash
cmake -S . -B build-test -DCMAKE_BUILD_TYPE=Release -DALPHA_BUILD_PLUGIN=OFF -DALPHA_BUILD_TESTS=ON
cmake --build build-test
./build-test/AlphaDVerxTest_artefacts/Release/AlphaDVerxTest
./build-test/AlphaDVerxBenchmark_artefacts/Release/AlphaDVerxBenchmark
```

### Struttura

```
Source/
  DSP/DereverbEngine.*      motore di de-riverbero (STFT, stima T60, bande)
  PluginProcessor.*         AudioProcessor JUCE, parametri, bypass, preset, stato
  Parameters.h / Presets.h  parametri automatizzabili e preset di fabbrica
  PluginEditor.*            interfaccia (1000×680, ridimensionabile 60–200 %)
  GUI/                      LookAndFeel verde/nero, VU, CRT, display a 7 segmenti, terminale
tests/EngineTest.cpp        test offline del motore
tests/DereverbBenchmark.cpp benchmark oggettivo (SDR, LSD, coda)
installer/                  script e istruzioni di installazione
.github/workflows/build.yml build Windows/macOS + pluginval + auval + release
```

### Licenza

Il codice usa il framework [JUCE 8](https://juce.com), distribuito sotto AGPLv3 oppure licenza commerciale
JUCE (gratuita "Starter" fino a 50k$ di fatturato). Se distribuisci il plug-in pubblicamente devi rispettare
una delle due. Il formato VST3 è un marchio di Steinberg Media Technologies GmbH.
"Clarity Vx" e "Waves" sono marchi dei rispettivi proprietari: Alpha D-VERX è un progetto indipendente e non
contiene codice né asset di terzi.

---

<a id="english"></a>
## 🇬🇧 English

**Real-time de-reverb for dialogue and sung vocals** — VST3 / AU / Standalone for Windows and macOS.

Alpha D-VERX removes room sound and reverb from voice recordings (podcasts, video interviews, film
dialogue, vocals recorded in untreated rooms) with a workflow similar to commercial "Pro" de-reverb
tools: one main knob, six bands adjustable up to 200 %, per-band solo / delta / bypass, and control
over the tail, early reflections and presence.

It works in **FL Studio**, Ableton Live, Cubase, Studio One, Reaper, Bitwig, Logic Pro (AU),
**DaVinci Resolve / Fairlight**, Premiere Pro, Audition, Final Cut Pro (AU) and any VST3/AU host.

---

### Download

Stable versions are on the repository's **[Releases](https://github.com/djfabiobachata/alpha-d-verx/releases)** page:

- `Alpha-D-VERX-Windows.zip` — VST3 (64-bit) + Standalone + `install-windows.bat`
- `Alpha-D-VERX-macOS.zip` — VST3 + AU + Standalone (Universal: Apple Silicon + Intel) + `install-macos.command`

Every push to `main` also builds the plug-in automatically with GitHub Actions:

1. Open the repository's **Actions** tab → latest run of *Build Alpha D-VERX*.
2. At the bottom of the page, under **Artifacts**, download `Alpha-D-VERX-Windows` or `Alpha-D-VERX-macOS`.
3. The zip contains the plug-in, the standalone app and the install script.

When the version in `CMakeLists.txt` changes (e.g. `1.1.0` → `1.2.0`) and reaches `main`, GitHub Actions
builds, validates and publishes the new release with the Windows and macOS zips automatically.

### Installation

| System | Format | Folder |
|---|---|---|
| Windows | VST3 | `C:\Program Files\Common Files\VST3\` |
| macOS | VST3 | `~/Library/Audio/Plug-Ins/VST3/` |
| macOS | AU | `~/Library/Audio/Plug-Ins/Components/` |

Or use the included scripts: `install-windows.bat` / `install-macos.command`.

- **FL Studio**: *Options → Manage plugins → Find more plugins*, then insert "Alpha D-VERX" in a Mixer slot of the vocal track.
- **DaVinci Resolve**: restart Resolve; the plug-in appears among the Fairlight audio effects (drag it onto the clip or the track).

#### macOS: "cannot be opened / developer cannot be verified" warning

The plug-in is not notarized by Apple (that requires a paid Apple Developer account), so macOS blocks
files downloaded from the internet. Nothing is wrong with the plug-in. Two ways to unblock it:

**Terminal (one command):** unzip the file in Downloads, open *Terminal* and paste:

```bash
xattr -cr ~/Downloads/Alpha-D-VERX-macOS && bash ~/Downloads/Alpha-D-VERX-macOS/install-macos.command
```

**Without Terminal:** double-click `install-macos.command` → click *Done* → *System Settings →
Privacy & Security* → at the bottom click **Open Anyway** → password → *Open*.

On Windows the equivalent warning is "Windows protected your PC": *More info → Run anyway*.

---

### Controls

| Section | Control | Function |
|---|---|---|
| **DE-REVERB** | Main knob (0–100) | Amount of reverb removed |
| | DIALOG / VOCAL | Profile for speech or for sung vocals (gentler on harmonics) |
| **ROOM METER** | VU | Reduction applied in real time |
| | EARLY | How close to the direct sound the suppression reaches (early reflections) |
| | TAIL | Tail smoothing: higher values = more natural, softer tail |
| | PRESENCE | Restores the "air" of the voice (2–8 kHz) after de-reverberation |
| **DECAY CIRCUITRY** | AUTO / MANUAL | Automatic estimate of the reverb time (T60) or manual setting |
| | T60 display | Detected room decay time |
| | DECAY TIME | Manual T60 (0.1–5 s) |
| **BAND MATRIX** | Analyzer | Input, reverb estimate and output; drag the markers to move the bands (double-click = reset) |
| | STRENGTH (×6) | Per-band de-reverb strength, 0–200 % |
| | SOLO / DELTA / BYP | Hear only this band / hear only the removed reverb / bypass the band |
| **OUTPUT** | VOICE / REVERB | Hear the clean voice or only the removed reverb (delta) |
| | LINK | Linked stereo processing (stable image) |
| | BYPASS | Latency-compensated bypass (no phase jump) |
| Top bar | IN / OUT | Input and output gain ±24 dB, with meters |

Factory presets: Default, Dialogue Light/Strong, Podcast, Video Interview, Large Hall Rescue,
Vocal Natural/Dry Booth, Tame Low & High Tails, Ambience Keeper.

### How it works

The engine works in the STFT domain (~43 ms FFT, 75 % overlap, sqrt-Hann windows) in two stages:

1. **Reverb estimation (stage 1)** — Habets' generalized statistical model: the reverb spectrum is
   tracked recursively and weighted by the direct-to-reverberant ratio, so a close-miked voice is not
   mistaken for reverb (EARLY sets how "aggressive" the model is). The late reverb is the delayed
   prediction, attenuated according to the room's decay.
2. **Blind T60 estimation** per octave: measures free-decay slopes after the end of syllables and
   phrases (linear regression with a linearity check), using a robust percentile.
3. **Gain (stage 2)** — per-bin "decision-directed" Wiener gain, weighted by the 6 bands, with:
   - extra subtraction only where the bin is dominated by reverb (Berouti style), so the voice stays intact;
   - **transient protection**: reverb is "smooth", so a sudden rise in energy is direct voice
     (consonants, attacks) and is not attenuated;
   - **musical-noise filter** (Esch & Vary): in tail-only frames, isolated "birdies" are levelled with
     their neighbours; frames containing voice keep full resolution;
   - **adaptive release**: at the end of a phrase the gain drops quickly (removing the loudest part of
     the tail), while the voice is present it stays smooth (TAIL).
4. Perfect overlap-add reconstruction: with De-Reverb at 0 the output is identical to the input (tested > 130 dB SNR).

#### Measurements (included benchmark, `AlphaDVerxBenchmark`)

Synthetic voice with simulated realistic reverb, T60 0.4/0.8/1.5 s, close/medium/distant microphone, De-Reverb 100:

| Version | SDR improvement | LSD improvement | Tail reduction between phrases |
|---|---|---|---|
| 1.0 | +1.18 dB | +1.90 dB | −8.6 dB |
| **1.1** | **+1.27 dB** | **+1.92 dB** | **−11.0 dB** |

In the regression test (longer pauses between syllables) the tail goes from −11…−18 dB (1.0) to
−18…−32 dB (1.1), with the voice unchanged.

Latency: 2560 samples at 44.1/48 kHz (5120 at 88.2/96 kHz, 10240 at 176.4/192 kHz), reported to the host
for automatic delay compensation (PDC). It is one FFT window plus one "hop": the extra hop lets the work
of each frame be spread over the following audio blocks, so even with tiny buffers (64 samples) no block
gets a CPU spike.

#### Performance (1.1.2)

- **Interface:** background and static parts cached at the screen's real resolution (1:1 copy, no
  rescaling every frame), one 30 Hz timer instead of six, each element is redrawn only when it changes,
  Metal rendering on macOS so the whole window is not redrawn, no animation when the window is closed
  or hidden.
- **Audio:** about 1.5–3.5 % of one core; the worst block with 64-sample buffers at 96 kHz dropped from
  ~450–680 µs (almost the whole time available) to ~70–90 µs.

> **Honest note:** commercial products such as Clarity Vx DeReverb Pro use neural networks trained on
> large datasets. Alpha D-VERX uses classic DSP instead (no AI model to download, very low CPU, zero
> dependencies). On room / office / small-to-medium hall reverb the result is very effective; on extreme
> reverb (churches, cathedrals) a neural network remains more transparent.

---

### Building from source

Requirements: CMake ≥ 3.22 and a C++17 compiler (Visual Studio 2022 or newer on Windows, Xcode on macOS).
JUCE 8 is downloaded automatically.

```bash
# Windows
cmake -S . -B build -A x64          # uses the installed Visual Studio version
cmake --build build --config Release

# macOS (Universal)
cmake -S . -B build -G Xcode
cmake --build build --config Release
```

The built files are in `build/AlphaDVerx_artefacts/Release/`.

Offline DSP test (transparency, reverb reduction, T60 estimation at 44.1/48/96/192 kHz) and benchmark:

```bash
cmake -S . -B build-test -DCMAKE_BUILD_TYPE=Release -DALPHA_BUILD_PLUGIN=OFF -DALPHA_BUILD_TESTS=ON
cmake --build build-test
./build-test/AlphaDVerxTest_artefacts/Release/AlphaDVerxTest
./build-test/AlphaDVerxBenchmark_artefacts/Release/AlphaDVerxBenchmark
```

### Project structure

```
Source/
  DSP/DereverbEngine.*      de-reverb engine (STFT, T60 estimation, bands)
  PluginProcessor.*         JUCE AudioProcessor, parameters, bypass, presets, state
  Parameters.h / Presets.h  automatable parameters and factory presets
  PluginEditor.*            user interface (1000×680, resizable 60–200 %)
  GUI/                      green/black LookAndFeel, VU, CRT, 7-segment display, terminal
tests/EngineTest.cpp        offline engine test
tests/DereverbBenchmark.cpp objective benchmark (SDR, LSD, tail)
installer/                  install scripts and instructions
.github/workflows/build.yml Windows/macOS build + pluginval + auval + release
```

### License

The code uses the [JUCE 8](https://juce.com) framework, distributed under AGPLv3 or a commercial JUCE
license (free "Starter" tier up to $50k revenue). If you distribute the plug-in publicly you must comply
with one of the two. VST3 is a trademark of Steinberg Media Technologies GmbH.
"Clarity Vx" and "Waves" are trademarks of their respective owners: Alpha D-VERX is an independent project
and contains no third-party code or assets.
