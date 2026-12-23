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

status=0

gcovr --filter src/ --exclude-throw-branches --fail-under-line 80 \
      --txt - --html-details "$output/report/index.html" \
      --markdown-summary "$output/summary.md" "$output" || status=1

gcovr --exclude-throw-branches --fail-under-line 85 \
      --filter 'src/Context\.' \
      --filter 'src/EffectPipeline\.' \
      --filter 'src/uniform/UniformBlock\.' \
      --filter 'src/GL/GL(StateGuard|Shader|Texture|Framebuffer|Mesh)\.' \
      --filter 'src/hosts/' \
      --txt - --markdown-summary "$output/critical-path.md" "$output" || status=1

{
    echo
    sed -e '/^# GCC Code Coverage Report/d' \
        -e 's/Overall coverage/Critical path coverage/' \
        "$output/critical-path.md"
} >> "$output/summary.md"
exit $status
