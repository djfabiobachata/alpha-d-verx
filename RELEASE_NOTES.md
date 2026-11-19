## Alpha D-VERX 1.1.1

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
