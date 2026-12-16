#!/bin/bash
# Runs every test, then fails if they cover less than 80 % of the lines of src/.
# Linux only: needs gcc and gcovr.

set -e

output=build/coverage
export XMAKE_CONFIGDIR="$PWD/$output/config"
rm -rf "$output"
mkdir -p "$output/report" "$XMAKE_CONFIGDIR"

xmake f -y -m debug -o "$output" --cxflags=--coverage --ldflags=--coverage
bash ./run-tests.sh

gcovr --filter src/ --exclude-throw-branches --fail-under-line 80 \
      --txt - --html-details "$output/report/index.html" \
      --markdown-summary "$output/summary.md" "$output"
