#!/bin/bash
# Run inside WSL: tests the lesson logic, builds in WSL's own disk (fast, and the
# SDK dislikes spaces in paths), then copies dashhund.pbw back here.
set -euo pipefail
export PATH="$HOME/.local/bin:$PATH"
cd "$(dirname "$0")"
src="$PWD"; work="$HOME/dashhund-build"
mkdir -p "$work"
gcc -Wall -Wextra -Werror -fsanitize=address,undefined -Isrc/c test/test_game.c src/c/game.c -o "$work/test_game"
"$work/test_game"
rm -rf "$work/src" "$work/resources"
cp -r src resources package.json wscript "$work/"
cd "$work"
pebble build
cp build/dashhund-build.pbw "$src/dashhund.pbw"
echo "wrote dashhund.pbw"
