#!/bin/bash
# Re-validate the tuned configurations of every instance in parallel.
#
# For each input_files/all_best_results_<instance>.txt this writes
# input_files/results_<instance>.csv and input_files/routes_<instance>.csv.
set -u

NCORES=${NCORES:-10}
TMAX=${TMAX:-60}

INPUT_FILES=(input_files/all_best_results_c{1..10}.txt)

chmod +x ./process_vrp.sh

echo "Starting parallel processing of ${#INPUT_FILES[@]} files using $NCORES cores (TMAX=$TMAX)..."

parallel -j "$NCORES" ./process_vrp.sh {} "$TMAX" ::: "${INPUT_FILES[@]}"

echo "All processing complete."
