#!/bin/sh
# Runs rules.py for each level with several seeds at the same time, and prints
# the runs that differ.  usage: many.sh [SEEDS [PASSES]]
cd "$(dirname "$0")" && make -s 2>/dev/null || exit 1
P=${PYTHON:-python3}
T=$(mktemp)
for l in 0 1 2 3; do for s in $(seq 1 "${1:-4}"); do $P rules.py $l $s "${2:-1500}" >> "$T" 2>&1 & done; done; wait
grep -v ' same for ' "$T" | cut -c1-400 | head -20
echo "$(grep -c ' same for ' "$T") runs are the same"
rm "$T"
