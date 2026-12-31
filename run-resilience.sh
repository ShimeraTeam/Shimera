#!/bin/bash
# Runs every resilience scenario, each in its own process, and writes a dated report.
# Usage: bash ./run-resilience.sh [report file]   (default: build/resilience-report.txt)

report=${1:-build/resilience-report.txt}
scenarios=(shader uniform depth resize no-context gpu-limit)

xmake build -y resilience >/dev/null || exit 1
mkdir -p "$(dirname "$report")"

{
    echo "Resilience scenarios"
    echo "Date: $(date '+%Y-%m-%d %H:%M:%S %z')"
    echo "Commit: $(git rev-parse --short HEAD 2>/dev/null || echo unknown)$(git diff --quiet 2>/dev/null || echo ' (with uncommitted changes)')"
    echo "System: $(uname -srm)"
    echo "Build: $(xmake show 2>/dev/null | sed 's/\x1b\[[0-9;]*m//g' | grep -m1 -i 'mode' | tr -s ' ' | sed 's/^ //')"
} > "$report"

failed=0
for scenario in "${scenarios[@]}"; do
    echo >> "$report"
    echo "==== $scenario" >> "$report"
    xmake run resilience "$scenario" >> "$report" 2>&1
    status=$?
    echo "EXIT CODE: $status" >> "$report"
    # A scenario that stops the program never prints its RESULT line.
    if [ "$status" -gt 2 ]; then
        echo "RESULT: not as expected, the program stopped" >> "$report"
    fi
    [ "$status" -ne 0 ] && failed=$((failed + 1))
done

echo >> "$report"
echo "$failed of ${#scenarios[@]} scenarios not as expected" >> "$report"
echo "Report written to $report"
