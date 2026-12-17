#!/bin/bash
# Re-run elite configurations on one instance and atomically write clean CSVs.
# Any solver/parser failure makes the whole file fail; partial CSVs are not
# promoted to results_<instance>.csv / routes_<instance>.csv.
set -u

INPUT_FILE=${1:?usage: process_vrp.sh <all_best_results_XXX.txt> [TMAX]}
TMAX=${2:-1800}
BASE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
OUTDIR=$(cd "$(dirname "$INPUT_FILE")" && pwd)
INPUT_FILE="$OUTDIR/$(basename "$INPUT_FILE")"

INSTANCE=$(basename "$INPUT_FILE" | sed -E 's/^all_best_results_(.*)\.txt$/\1/')
OUTPUT_FILE="$OUTDIR/results_${INSTANCE}.csv"
ROUTES_FILE="$OUTDIR/routes_${INSTANCE}.csv"
PROCESSED=$(mktemp)
TMP_OUT=$(mktemp)
RUNS_TMP=$(mktemp "$OUTDIR/.results_${INSTANCE}.XXXXXX.tmp")
ROUTES_TMP=$(mktemp "$OUTDIR/.routes_${INSTANCE}.XXXXXX.tmp")
trap 'rm -f "$PROCESSED" "$TMP_OUT" "$RUNS_TMP" "$ROUTES_TMP"' EXIT

current_seed=""
overall_status=0
run_count=0
while IFS= read -r line; do
    if [[ $line =~ Results\ from\ Seed\ ([0-9]+): ]]; then
        current_seed="${BASH_REMATCH[1]}"
        continue
    fi
    if [[ $line =~ ^([0-9]+)\ RCL\ ([0-9.]+)\ PERT\ ([0-9]+)\ IDSEQ\ ([0-9]+) ]]; then
        id="${BASH_REMATCH[1]}"
        rcl="${BASH_REMATCH[2]}"
        pert="${BASH_REMATCH[3]}"
        idseq="${BASH_REMATCH[4]}"
        if [[ -z "$current_seed" ]]; then
            echo "ERROR: configuration found before a seed header in $INPUT_FILE" >&2
            overall_status=1
            continue
        fi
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
            echo "  ERROR: MCGB exited with status $status" >&2
            overall_status=1
            continue
        fi
        if ! python3 "$BASE/parse_mcgb_output.py" "$TMP_OUT" \
            --seed "$current_seed" --config-id "$id" --rcl "$rcl" \
            --pert "$pert" --idseq "$idseq" --elapsed "$elapsed" \
            --run-csv "$RUNS_TMP" --routes-csv "$ROUTES_TMP"; then
            echo "  ERROR: invalid MCGB output; rejecting $INPUT_FILE" >&2
            overall_status=1
            continue
        fi
        run_count=$((run_count + 1))
    fi
done < "$INPUT_FILE"

if [[ $run_count -eq 0 ]]; then
    echo "ERROR: no valid configurations found in $INPUT_FILE" >&2
    overall_status=1
fi
if [[ $overall_status -ne 0 ]]; then
    echo "ERROR: processing failed for $INPUT_FILE; no CSV files were replaced." >&2
    exit 1
fi

if ! mv -- "$RUNS_TMP" "$OUTPUT_FILE" || ! mv -- "$ROUTES_TMP" "$ROUTES_FILE"; then
    echo "ERROR: could not promote completed CSV output for $INSTANCE" >&2
    exit 1
fi
echo "Done: $OUTPUT_FILE"
echo "      $ROUTES_FILE"
