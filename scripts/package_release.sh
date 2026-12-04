#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

SKIP_BUILD=0
UNIVERSAL=1
for arg in "$@"; do
  case "$arg" in
    --skip-build) SKIP_BUILD=1 ;;
    --native) UNIVERSAL=0 ;;
    *) echo "Unknown option: $arg" >&2; exit 2 ;;
  esac
done

VERSION="$(grep -E '^project\(OpenRigGuitarStudio VERSION ' CMakeLists.txt | sed -E 's/.*VERSION ([0-9]+\.[0-9]+\.[0-9]+).*/\1/')"
if [[ -z "$VERSION" ]]; then
  echo "Failed to detect version from CMakeLists.txt" >&2
  exit 1
fi

if [[ "$SKIP_BUILD" -eq 0 ]]; then
  UNI_FLAG="ON"
  if [[ "$UNIVERSAL" -eq 0 ]]; then
    UNI_FLAG="OFF"
  fi
  cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DOPENRIG_UNIVERSAL="$UNI_FLAG"
  cmake --build build
  ./build/OpenRigDspTests_artefacts/Release/OpenRigDspTests
  ./build/OpenRigVst3HostTest_artefacts/Release/OpenRigVst3HostTest \
    "./build/OpenRigGuitarStudio_artefacts/Release/VST3/OpenRig Guitar Studio.vst3"
fi

ARCH_LABEL="macOS-Universal"
if [[ "$UNIVERSAL" -eq 0 ]]; then
  ARCH_LABEL="macOS-$(uname -m)"
fi

STAGE_DIR="dist/OpenRig-Guitar-Studio-v${VERSION}-${ARCH_LABEL}"
ZIP_PATH="dist/OpenRig-Guitar-Studio-v${VERSION}-${ARCH_LABEL}.zip"
SHA_PATH="${ZIP_PATH}.sha256"

rm -rf "$STAGE_DIR" "$ZIP_PATH" "$SHA_PATH"
mkdir -p "$STAGE_DIR"

cp -R "build/OpenRigGuitarStudio_artefacts/Release/VST3/OpenRig Guitar Studio.vst3" "$STAGE_DIR/"
cp -R "build/OpenRigGuitarStudio_artefacts/Release/AU/OpenRig Guitar Studio.component" "$STAGE_DIR/"
cp -R "build/OpenRigGuitarStudio_artefacts/Release/Standalone/OpenRig Guitar Studio.app" "$STAGE_DIR/"
cp LICENSE THIRD_PARTY_NOTICES.md README.md "$STAGE_DIR/"

cat > "$STAGE_DIR/INSTALL.txt" <<'EOF'
OpenRig Guitar Studio — macOS Installation
==========================================

1. Copy "OpenRig Guitar Studio.vst3" to:
     ~/Library/Audio/Plug-Ins/VST3/
   (or /Library/Audio/Plug-Ins/VST3/ for all users)

2. Copy "OpenRig Guitar Studio.component" to:
     ~/Library/Audio/Plug-Ins/Components/
   (or /Library/Audio/Plug-Ins/Components/ for all users)

3. Optional: Copy "OpenRig Guitar Studio.app" to /Applications/

User presets are stored in:
  ~/Documents/OpenRig Presets/
EOF

(cd dist && ditto -c -k --sequesterRsrc --keepParent "OpenRig-Guitar-Studio-v${VERSION}-${ARCH_LABEL}" "$(basename "$ZIP_PATH")")
(cd dist && shasum -a 256 "$(basename "$ZIP_PATH")" > "$(basename "$SHA_PATH")")
rm -rf "$STAGE_DIR"

echo "Packaged release:"
ls -lh "$ZIP_PATH" "$SHA_PATH"
