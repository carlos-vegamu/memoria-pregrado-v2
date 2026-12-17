#!/bin/bash
# Re-validate the tuned configurations of every instance in parallel.
#
# For each input_files/all_best_results_<instance>.txt this writes
# input_files/results_<instance>.csv and input_files/routes_<instance>.csv.
set -u

BASE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
cd "$BASE" || exit 1

NCORES=${NCORES:-10}
TMAX=${TMAX:-1800}

# Explicit files win; otherwise use every extracted elite file.
if (( $# > 0 )); then
    INPUT_FILES=("$@")
else
    shopt -s nullglob
    INPUT_FILES=(input_files/all_best_results_*.txt)
fi

if (( ${#INPUT_FILES[@]} == 0 )); then
    echo "No input_files/all_best_results_*.txt found; run extractDataPerInstanceUtil.py first." >&2
    exit 1
fi

chmod +x ./process_vrp.sh

echo "Starting parallel processing of ${#INPUT_FILES[@]} files using $NCORES cores (TMAX=$TMAX)..."

parallel -j "$NCORES" ./process_vrp.sh {} "$TMAX" ::: "${INPUT_FILES[@]}"
status=$?
if [[ $status -ne 0 ]]; then
    echo "ERROR: one or more rescoring jobs failed (parallel status=$status)." >&2
    exit "$status"
fi

echo "All processing complete."
