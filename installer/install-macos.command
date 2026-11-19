#!/bin/bash
# ==========================================================
#  Alpha D-VERX - installazione per macOS (VST3 + AU)
#  Alpha D-VERX - macOS installer (VST3 + AU)
#  Doppio clic su questo file dal Finder. / Double-click this file in Finder.
# ==========================================================
set -e
cd "$(dirname "$0")"

VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3_DIR" "$AU_DIR"

rm -rf "$VST3_DIR/Alpha D-VERX.vst3" "$AU_DIR/Alpha D-VERX.component"
cp -R "Alpha D-VERX.vst3" "$VST3_DIR/"
cp -R "Alpha D-VERX.component" "$AU_DIR/"

# rimuove la quarantena di Gatekeeper (il plug-in non e' notarizzato da Apple)
# removes the Gatekeeper quarantine (the plug-in is not notarized by Apple)
xattr -dr com.apple.quarantine "$VST3_DIR/Alpha D-VERX.vst3" 2>/dev/null || true
xattr -dr com.apple.quarantine "$AU_DIR/Alpha D-VERX.component" 2>/dev/null || true
xattr -dr com.apple.quarantine "Alpha D-VERX.app" 2>/dev/null || true

# forza macOS a ri-scansionare gli Audio Unit / force macOS to rescan Audio Units
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo ""
echo "Alpha D-VERX installato / installed:"
echo "  VST3: $VST3_DIR/Alpha D-VERX.vst3"
echo "  AU:   $AU_DIR/Alpha D-VERX.component"
echo ""
echo "Riavvia la tua DAW / DaVinci Resolve per vederlo."
echo "Restart your DAW / DaVinci Resolve to see it."
