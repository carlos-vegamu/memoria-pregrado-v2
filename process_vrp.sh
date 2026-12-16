#!/bin/bash
# Re-run the elite configurations found by irace on one instance and write
# clean CSV output.
#
# Usage: ./process_vrp.sh <all_best_results_XXX.txt> [TMAX]
#
# Produces, next to the input file:
#   results_<instance>.csv  one row per (seed, configuration)
#   routes_<instance>.csv   one row per route
set -u

INPUT_FILE=${1:?usage: process_vrp.sh <all_best_results_XXX.txt> [TMAX]}
TMAX=${2:-60}
BASE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
OUTDIR=$(cd "$(dirname "$INPUT_FILE")" && pwd)
INPUT_FILE="$OUTDIR/$(basename "$INPUT_FILE")"

INSTANCE=$(basename "$INPUT_FILE" | sed -E 's/^all_best_results_(.*)\.txt$/\1/')
OUTPUT_FILE="$OUTDIR/results_${INSTANCE}.csv"
ROUTES_FILE="$OUTDIR/routes_${INSTANCE}.csv"
PROCESSED=$(mktemp)
TMP_OUT=$(mktemp)
trap 'rm -f "$PROCESSED" "$TMP_OUT"' EXIT

rm -f "$OUTPUT_FILE" "$ROUTES_FILE"

current_seed=""
while IFS= read -r line; do
    if [[ $line =~ Results\ from\ Seed\ ([0-9]+): ]]; then
        current_seed="${BASH_REMATCH[1]}"
        continue
    fi
    # "1 RCL 0.8960 PERT 1 IDSEQ 3 + mean value 663.174"
    # "1 RCL 0.8960 PERT 1 + mean value 663.174"   (ILS_reduced.config: IDSEQ fixed to 0)
    if [[ $line =~ ^([0-9]+)\ RCL\ ([0-9.]+)\ PERT\ ([0-9]+)(\ IDSEQ\ ([0-9]+))? ]]; then
        id="${BASH_REMATCH[1]}"
        rcl="${BASH_REMATCH[2]}"
        pert="${BASH_REMATCH[3]}"
        idseq="${BASH_REMATCH[5]:-0}"
        key="${current_seed}_${rcl}_${pert}_${idseq}"
        if grep -qxF "$key" "$PROCESSED"; then
            continue
        fi
        echo "$key" >> "$PROCESSED"

        echo "instance=$INSTANCE seed=$current_seed id=$id RCL=$rcl PERT=$pert IDSEQ=$idseq"
        start_time=$(date +%s.%N)
        (cd "$BASE" && ./MCGB "$INSTANCE" "$current_seed" "$rcl" "$TMAX" "$pert" "$idseq" > "$TMP_OUT" 2>&1)
        status=$?
        end_time=$(date +%s.%N)
        elapsed=$(awk -v a="$start_time" -v b="$end_time" 'BEGIN { printf "%.6f", b - a }')

        if [[ $status -ne 0 ]]; then
            echo "  WARNING: MCGB exited with status $status" >&2
        fi

        python3 "$BASE/parse_mcgb_output.py" "$TMP_OUT" \
            --seed "$current_seed" --config-id "$id" --rcl "$rcl" \
            --pert "$pert" --idseq "$idseq" --elapsed "$elapsed" \
            --run-csv "$OUTPUT_FILE" --routes-csv "$ROUTES_FILE"
    fi
done < "$INPUT_FILE"

echo "Done: $OUTPUT_FILE"
echo "      $ROUTES_FILE"
