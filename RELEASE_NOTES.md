## Alpha D-VERX 1.1.3

**[🇮🇹 Italiano](#italiano)** · **[🇬🇧 English](#english)**

<a id="italiano"></a>
### 🇮🇹 Italiano

**Download**
- `Alpha-D-VERX-Windows.zip`: VST3 (64 bit) + Standalone + `install-windows.bat`
- `Alpha-D-VERX-macOS.zip`: VST3 + AU + Standalone (Universal: Apple Silicon + Intel) + `install-macos.command`

**Installazione su Mac.** Il plug-in non è notarizzato da Apple, quindi macOS mostra "non può essere aperto".
Decomprimi lo zip in Download, apri *Terminale* e incolla:

```bash
xattr -cr ~/Downloads/Alpha-D-VERX-macOS && bash ~/Downloads/Alpha-D-VERX-macOS/install-macos.command
```

Oppure: doppio clic su `install-macos.command` → *Fine* → *Impostazioni di Sistema → Privacy e sicurezza* → **Apri comunque**.

**Installazione su Windows.** Doppio clic su `install-windows.bat`. Se compare "Windows ha protetto il PC": *Ulteriori informazioni → Esegui comunque*.

**Novità 1.1.3 — niente più blocchi**
- **Correzione: il plug-in poteva bloccarsi dopo un po'.** Dopo qualche minuto di utilizzo poteva ammutolirsi (o smettere di lavorare) finché non veniva tolto dalla traccia e rimesso. La causa era un valore non valido (NaN / Inf, per esempio dalla DAW o da un altro plug-in) che restava intrappolato nell'elaborazione. Ora l'ingresso non valido viene ripulito e, se qualcosa va storto all'interno, il plug-in si azzera da solo entro un blocco audio e continua a funzionare.

**Novità 1.1.2 — molto più leggero**
- **Interfaccia molto più leggera**: sfondo in cache alla risoluzione reale dello schermo (disegno dello sfondo ~4,5 volte più veloce), un solo timer invece di sei, ogni elemento si ridisegna solo se cambia, rendering Metal su macOS. Prima l'interfaccia ridisegnava quasi tutta la finestra decine di volte al secondo, rallentando il sistema e la DAW.
- **Niente più picchi di CPU nell'audio**: il lavoro di ogni frame ora è distribuito sui blocchi audio successivi. Con buffer da 64 campioni a 96 kHz il blocco peggiore passa da ~450–680 µs (quasi tutto il tempo disponibile) a ~70–90 µs.
- Calcoli interni ottimizzati (circa −25 % di CPU media), suono identico (stessi risultati nel benchmark).
- La latenza passa a 2560 campioni a 48 kHz (~53 ms) ed è compensata automaticamente dalla DAW.

**Novità 1.1.1**
- Istruzioni, script di installazione e README ora anche in inglese.
- Istruzioni per l'avviso di sicurezza di macOS incluse nello zip.

**Novità 1.1.0**
- Motore a due stadi: modello del riverbero ricorsivo e pesato per il rapporto diretto/riverbero, che rovina meno le voci riprese da vicino.
- Protezione dei transienti: consonanti e attacchi della voce non vengono attenuati.
- Filtro anti "musical noise": niente "fischietti" metallici nelle code.
- Rilascio adattivo: la coda a fine frase viene tolta più in fretta, la voce resta morbida.
- Riduzione media della coda tra le frasi da −8,6 dB a −11 dB nel benchmark più severo, e da −11…−18 dB a −18…−32 dB nel test di regressione, con la voce invariata.

**Verifiche:** Windows pluginval livello 5 · macOS pluginval livello 5 + auval · test DSP a 44.1/48/96/192 kHz.

<a id="english"></a>
### 🇬🇧 English

**Download**
- `Alpha-D-VERX-Windows.zip`: VST3 (64-bit) + Standalone + `install-windows.bat`
- `Alpha-D-VERX-macOS.zip`: VST3 + AU + Standalone (Universal: Apple Silicon + Intel) + `install-macos.command`

**Installing on Mac.** The plug-in is not notarized by Apple, so macOS says it "cannot be opened".
Unzip the file in Downloads, open *Terminal* and paste:

```bash
xattr -cr ~/Downloads/Alpha-D-VERX-macOS && bash ~/Downloads/Alpha-D-VERX-macOS/install-macos.command
```

Or: double-click `install-macos.command` → *Done* → *System Settings → Privacy & Security* → **Open Anyway**.

**Installing on Windows.** Double-click `install-windows.bat`. If "Windows protected your PC" appears: *More info → Run anyway*.

**What's new in 1.1.3 — no more lock-ups**
- **Fixed: the plug-in could stop working after a while.** After some minutes of use it could go silent (or stop processing) until it was removed from the track and inserted again. The cause was an invalid value (NaN / Inf, for example from the host or another plug-in) getting stuck inside the processing. Invalid input is now cleaned, and if anything goes wrong inside, the plug-in resets itself within one audio block and keeps working.

**What's new in 1.1.2 — much lighter**
- **Much lighter interface**: background cached at the screen's real resolution (background drawing ~4.5× faster), one timer instead of six, each element redraws only when it changes, Metal rendering on macOS. Previously the interface redrew almost the whole window dozens of times per second, slowing down the system and the DAW.
- **No more audio CPU spikes**: each frame's work is now spread across the following audio blocks. With 64-sample buffers at 96 kHz the worst block drops from ~450–680 µs (almost the whole time available) to ~70–90 µs.
- Optimised internal maths (about −25 % average CPU), identical sound (same benchmark results).
- Latency is now 2560 samples at 48 kHz (~53 ms), compensated automatically by the DAW.

**What's new in 1.1.1**
- Instructions, install scripts and README are now also in English.
- Instructions for the macOS security warning are included in the zip.

**What's new in 1.1.0**
- Two-stage engine: recursive reverb model weighted by the direct-to-reverberant ratio, which damages close-miked voices less.
- Transient protection: consonants and vocal attacks are no longer attenuated.
- Musical-noise filter: no more metallic "birdies" in the tails.
- Adaptive release: the tail at the end of phrases is removed faster, while the voice stays smooth.
- Average tail reduction between phrases improved from −8.6 dB to −11 dB in the harder benchmark, and from −11…−18 dB to −18…−32 dB in the regression test, with the voice unchanged.

**Validation:** Windows pluginval level 5 · macOS pluginval level 5 + auval · DSP tests at 44.1/48/96/192 kHz.
