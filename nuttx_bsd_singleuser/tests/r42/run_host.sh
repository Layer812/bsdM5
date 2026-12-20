#!/usr/bin/env bash
# Host regression against editable R42 source; no hardware operations.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
PORT=$(cd "$HERE/../.." && pwd)
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
python3 "$PORT/tests/run_r28_c6_host.py"
python3 "$HERE/test_vt100.py"
mkdir "$TMP/ui-source"
cp "$PORT/src/"bsd_c6_ui.{c,h} "$PORT/src/bsd_c6_wifi.h" "$TMP/ui-source/"
cc -std=c11 -D_DEFAULT_SOURCE -Wall -Wextra -Werror -fsanitize=undefined -pthread \
  -I"$HERE/fixtures" -I"$TMP/ui-source" -I"$PORT/c6" \
  "$HERE/test_ui.c" -o "$TMP/ui"
"$TMP/ui"
