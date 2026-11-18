## Alpha D-VERX 1.1.0

**Download**
- `Alpha-D-VERX-Windows.zip`: VST3 (64 bit) + Standalone + `install-windows.bat`
- `Alpha-D-VERX-macOS.zip`: VST3 + AU + Standalone (Universal: Apple Silicon + Intel) + `install-macos.command`

Per installare, decomprimi lo zip e avvia lo script di installazione (istruzioni nei file `INSTALL-*.txt`).

### Novità
- **Motore a due stadi**: modello del riverbero ricorsivo e pesato per il rapporto diretto/riverbero, che rovina meno le voci riprese da vicino.
- **Protezione dei transienti**: consonanti e attacchi della voce non vengono più attenuati.
- **Filtro anti "musical noise"**: niente "fischietti" metallici nelle code.
- **Rilascio adattivo**: la coda alla fine delle frasi viene tolta più in fretta, ma la voce resta morbida.
- Sottrazione più forte solo dove c'è solo riverbero.
- Riduzione media della coda tra le frasi da −8,6 dB a −11 dB nel benchmark più severo, e da −11…−18 dB a −18…−32 dB nel test di regressione, con la voce invariata.
- Benchmark oggettivo incluso (`AlphaDVerxBenchmark`).

### Verifiche
- Windows: pluginval livello 5 superato.
- macOS: pluginval livello 5 e auval (Apple Audio Unit) superati.
- Test DSP a 44.1, 48, 96 e 192 kHz superati.

Nota: il plug-in non è firmato da Apple né da Microsoft. Al primo avvio macOS può chiedere conferma (lo script di installazione rimuove la quarantena); Windows SmartScreen può mostrare un avviso per lo Standalone.
