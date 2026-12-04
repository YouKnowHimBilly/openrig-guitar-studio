#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

if ! command -v gh >/dev/null 2>&1; then
  echo "GitHub CLI (gh) is not installed. Run: brew install gh" >&2
  exit 1
fi

if ! gh auth status >/dev/null 2>&1; then
  echo "GitHub CLI is not authenticated. Run: gh auth login" >&2
  exit 1
fi

VERSION="$(grep -E '^project\(OpenRigGuitarStudio VERSION ' CMakeLists.txt | sed -E 's/.*VERSION ([0-9]+\.[0-9]+\.[0-9]+).*/\1/')"
TAG="v${VERSION}"
REPO_OWNER="YouKnowHimBilly"
REPO_NAME="openrig-guitar-studio"
FULL_REPO="${REPO_OWNER}/${REPO_NAME}"

# Create repo if it does not exist yet
if ! gh repo view "$FULL_REPO" >/dev/null 2>&1; then
  gh repo create "$FULL_REPO" --public \
    --description "OpenRig Guitar Studio — DRM-free Microsoft Windows (x86/x64) & macOS (Universal) VST3/AU/Standalone guitar amp, Neural Amp Modeler (.nam), IR cabinet & FX studio" \
    --source=. --remote=origin
fi

if ! git remote get-url origin >/dev/null 2>&1; then
  git remote add origin "https://github.com/${FULL_REPO}.git"
fi

# Package universal release & push source + tag
./scripts/package_release.sh
git push -u origin main

if ! git rev-parse "$TAG" >/dev/null 2>&1; then
  git tag -a "$TAG" -m "OpenRig Guitar Studio ${TAG}"
fi
git push origin "$TAG"

ZIP_PATH="dist/OpenRig-Guitar-Studio-${TAG}-macOS-Universal.zip"
SHA_PATH="${ZIP_PATH}.sha256"

if gh release view "$TAG" --repo "$FULL_REPO" >/dev/null 2>&1; then
  gh release upload "$TAG" "$ZIP_PATH" "$SHA_PATH" --clobber --repo "$FULL_REPO"
else
  gh release create "$TAG" "$ZIP_PATH" "$SHA_PATH" \
    --repo "$FULL_REPO" \
    --title "OpenRig Guitar Studio ${TAG}" \
    --generate-notes
fi

echo "Published ${FULL_REPO} ${TAG}!"
