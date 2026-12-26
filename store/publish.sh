#!/bin/bash
# Creates the Pebble appstore listing. Run inside WSL, once, after `pebble login`.
# THE APP GOES LIVE STRAIGHT AWAY: the store has no review step.
# Build first with build.sh. The tool cannot set the banner; see LISTING.md.
set -euo pipefail
export PATH="$HOME/.local/bin:$PATH"
cd "$(dirname "$0")/.."
version=$(python3 -c 'import json; print(json.load(open("package.json"))["version"])')
pebble publish --non-interactive --pbw dashhund.pbw --is-published \
  --name "Dashhund: Learn Morse Code" --version "$version" --category games \
  --description "$(cat store/description.txt)" \
  --source https://github.com/CATEIN/dashhund \
  --release-notes "First release." \
  --icon-small store/icon_80.png --icon-large store/icon_144.png \
  --screenshots store/screenshots/*
