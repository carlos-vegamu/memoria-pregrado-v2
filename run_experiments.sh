#!/bin/bash

# Preferred usage: pass the table exported by the Colab pipeline.
#   instance,model,RCL,PERT,IDSEQ,TMAX
#
#   PREDICTIONS=predictedResultsFiles_v74/predicted_params.csv \
#   RESULTS_DIR=predictedResultsFiles_v74 ./run_experiments.sh
#
# PREDICTIONS is required unless ALLOW_LEGACY=1 explicitly selects the obsolete
# hard-coded table for a smoke test. Outputs default to
# predictedResultsFiles_v74 so they never mix with the archived pre-fix
# campaign in predictedResultsFiles2/.

set -u

BASE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
cd "$BASE" || exit 1

CAMPAIGN_STATUS=0
EXPECTED_RUNS=0
SUCCESSFUL_RUNS=0

# Define the number of runs (defaults to the SEEDS list length, or 10)
NUM_RUNS=${NUM_RUNS:-}

# Optional fixed seed list, e.g. SEEDS="129 137 279". When empty, one random
# seed is generated per repetition and written to the log.
SEEDS=${SEEDS:-}

# Define a log file for all results
LOG_FILE=${LOG_FILE:-mcgb_experiment_log.txt}

# Define the directory to store individual prediction result files
RESULTS_DIR=${RESULTS_DIR:-predictedResultsFiles_v74}

# Predictions table exported by the notebooks (required for real campaigns):
#   instance,model,RCL,PERT,IDSEQ,TMAX
PREDICTIONS=${PREDICTIONS:-}
ALLOW_LEGACY=${ALLOW_LEGACY:-0}

if [[ -z "$PREDICTIONS" && "$ALLOW_LEGACY" != "1" ]]; then
    echo "error: PREDICTIONS is required. The obsolete hard-coded table is available only for explicit smoke tests with ALLOW_LEGACY=1." >&2
    exit 1
fi

# Create the results directory if it doesn't exist. Refuse to mix campaigns or
# destroy an earlier log; predicted_params.csv may live in RESULTS_DIR.
mkdir -p "$RESULTS_DIR" || exit 1
shopt -s nullglob
existing_results=("$RESULTS_DIR"/results_*.txt)
if (( ${#existing_results[@]} > 0 )); then
    echo "error: RESULTS_DIR already contains results_*.txt; use a fresh directory: $RESULTS_DIR" >&2
    exit 1
fi
if [[ -e "$LOG_FILE" ]]; then
    echo "error: LOG_FILE already exists; use a fresh log path: $LOG_FILE" >&2
    exit 1
fi
> "$LOG_FILE" || exit 1

echo "Starting MCGB Algorithm Experiment" | tee -a "$LOG_FILE"
echo "----------------------------------" | tee -a "$LOG_FILE"
echo "" | tee -a "$LOG_FILE"

# Run one configuration. Only valid, complete output is promoted to its final
# filename. Existing files are never overwritten; use a fresh RESULTS_DIR.
run_mcgb() {
    local config_name=$1
    local seed=$2
    local param3=$3
    local param4=$4
    local param5=$5
    local param6=$6
    local algorithm_type=$7
    local output_file="${RESULTS_DIR}/results_${config_name}_seed_${seed}_${algorithm_type}.txt"
    local tmp_output
    local start_time end_time total_real_time mcgb_exit_status

    EXPECTED_RUNS=$((EXPECTED_RUNS + 1))
    if [[ -e "$output_file" ]]; then
        echo "ERROR: refusing to overwrite existing result: $output_file" | tee -a "$LOG_FILE" >&2
        CAMPAIGN_STATUS=1
        return 1
    fi
    tmp_output=$(mktemp "${output_file}.tmp.XXXXXX") || {
        CAMPAIGN_STATUS=1
        return 1
    }

    echo "Running $algorithm_type MCGB with config: $config_name, seed: $seed" | tee -a "$LOG_FILE"
    echo "Command: ./MCGB $config_name $seed $param3 $param4 $param5 $param6" | tee -a "$LOG_FILE"

    start_time=$(date +%s.%N)
    /usr/bin/time -v ./MCGB "$config_name" "$seed" "$param3" "$param4" "$param5" "$param6" \
        2>> "$LOG_FILE" > "$tmp_output"
    mcgb_exit_status=$?
    end_time=$(date +%s.%N)
    total_real_time=$(echo "$end_time - $start_time" | bc)

    echo "MCGB Exit Status: $mcgb_exit_status" | tee -a "$LOG_FILE"
    echo "Total Real Time for this run: $total_real_time seconds" | tee -a "$LOG_FILE"

    if [[ $mcgb_exit_status -eq 0 ]] \
        && python3 ./parse_mcgb_output.py "$tmp_output" --check-only; then
        if mv -- "$tmp_output" "$output_file"; then
            SUCCESSFUL_RUNS=$((SUCCESSFUL_RUNS + 1))
            echo "Output saved to: $output_file" | tee -a "$LOG_FILE"
        else
            rm -f -- "$tmp_output"
            CAMPAIGN_STATUS=1
            mcgb_exit_status=1
            echo "ERROR: could not promote MCGB output to $output_file" | tee -a "$LOG_FILE" >&2
        fi
    else
        rm -f -- "$tmp_output"
        CAMPAIGN_STATUS=1
        echo "ERROR: rejected failed or invalid MCGB output for $config_name/$algorithm_type seed=$seed" \
            | tee -a "$LOG_FILE" >&2
        mcgb_exit_status=1
    fi
    echo "----------------------------------" | tee -a "$LOG_FILE"
    echo "" | tee -a "$LOG_FILE"
    return "$mcgb_exit_status"
}

run_legacy_table() {
    local CURRENT_SEED=$1
    local i=$2

    # --- XGB Configurations ---
    echo "--- Running XGB Configurations (Run $i) ---" | tee -a $LOG_FILE
    run_mcgb c11 "$CURRENT_SEED" 0.585260 3600 4 2 "XGB"
    run_mcgb c13 "$CURRENT_SEED" 0.594210 3600 4 2 "XGB"
    run_mcgb c14 "$CURRENT_SEED" 0.580117 3600 1 2 "XGB"
    run_mcgb c16 "$CURRENT_SEED" 0.594210 3600 2 2 "XGB"
    run_mcgb c18 "$CURRENT_SEED" 0.580117 3600 1 2 "XGB"
    run_mcgb c22 "$CURRENT_SEED" 0.613733 3600 1 2 "XGB"
    run_mcgb a62-DB "$CURRENT_SEED" 0.599892 7200 4 2 "XGB"
    run_mcgb a80-DB "$CURRENT_SEED" 0.580117 10800 4 2 "XGB"

    # --- Feed Forward Configurations ---
    echo "--- Running Feed Forward Configurations (Run $i) ---" | tee -a $LOG_FILE
    run_mcgb c11 "$CURRENT_SEED" 0.668439 3600 2 5 "Feed Forward"
    run_mcgb c13 "$CURRENT_SEED" 0.650567 3600 3 19 "Feed Forward"
    run_mcgb c14 "$CURRENT_SEED" 0.668439 3600 1 5 "Feed Forward"
    run_mcgb c16 "$CURRENT_SEED" 0.668439 3600 1 1 "Feed Forward"
    run_mcgb c18 "$CURRENT_SEED" 0.650567 3600 1 5 "Feed Forward"
    run_mcgb c22 "$CURRENT_SEED" 0.668439 3600 2 22 "Feed Forward"
    run_mcgb a62-DB "$CURRENT_SEED" 0.691567 7200 2 8 "Feed Forward"
    run_mcgb a80-DB "$CURRENT_SEED" 0.680567 10800 2 14 "Feed Forward"

    # --- Merge Configurations ---
    echo "--- Running Merge Configurations (Run $i) ---" | tee -a $LOG_FILE
    run_mcgb c11 "$CURRENT_SEED" 0.585260 3600 4 5 "Merge"
    run_mcgb c13 "$CURRENT_SEED" 0.594210 3600 4 19 "Merge"
    run_mcgb c14 "$CURRENT_SEED" 0.580117 3600 1 5 "Merge"
    run_mcgb c16 "$CURRENT_SEED" 0.594210 3600 2 1 "Merge"
    run_mcgb c18 "$CURRENT_SEED" 0.580117 3600 1 5 "Merge"
    run_mcgb c22 "$CURRENT_SEED" 0.613733 3600 1 22 "Merge"
    run_mcgb a62-DB "$CURRENT_SEED" 0.599892 7200 4 8 "Merge"
    run_mcgb a80-DB "$CURRENT_SEED" 0.580117 10800 4 14 "Merge"
}

run_predictions_table() {
    local CURRENT_SEED=$1
    local row instance model rcl pert idseq tmax
    while IFS=, read -r instance model rcl pert idseq tmax || [[ -n "$instance" ]]; do
        instance=${instance%$'\r'}
        model=${model%$'\r'}
        tmax=${tmax%$'\r'}
        [[ -z "$instance" || "$instance" == "instance" || "$instance" == \#* ]] && continue
        if [[ -z "$model" || -z "$rcl" || -z "$pert" || -z "$idseq" || -z "$tmax" ]]; then
            echo "ERROR: malformed predictions row for '$instance'; expected instance,model,RCL,PERT,IDSEQ,TMAX" | tee -a "$LOG_FILE" >&2
            CAMPAIGN_STATUS=1
            continue
        fi
        run_mcgb "$instance" "$CURRENT_SEED" "$rcl" "$tmax" "$pert" "$idseq" "$model"
    done < "$PREDICTIONS"
}

if [[ -n "$PREDICTIONS" ]]; then
    if [[ ! -r "$PREDICTIONS" ]]; then
        echo "error: predictions file not found: $PREDICTIONS" >&2
        exit 1
    fi
    python3 ./validate_predictions.py "$PREDICTIONS" || exit 1
    echo "Using predictions from: $PREDICTIONS" | tee -a "$LOG_FILE"
fi

if [[ -n "$NUM_RUNS" ]] && ! [[ "$NUM_RUNS" =~ ^[1-9][0-9]*$ ]]; then
    echo "error: NUM_RUNS must be a positive integer" >&2
    exit 1
fi
if [[ -n "$SEEDS" ]]; then
    read -r -a SEED_ARRAY <<< "$SEEDS"
    NUM_RUNS=${NUM_RUNS:-${#SEED_ARRAY[@]}}
    if (( NUM_RUNS > ${#SEED_ARRAY[@]} )); then
        echo "error: NUM_RUNS=$NUM_RUNS but SEEDS only has ${#SEED_ARRAY[@]} values" >&2
        exit 1
    fi
else
    SEED_ARRAY=()
    NUM_RUNS=${NUM_RUNS:-10}
fi

if ! [[ "$NUM_RUNS" =~ ^[1-9][0-9]*$ ]]; then
    echo "error: NUM_RUNS must be a positive integer" >&2
    exit 1
fi
if [[ -n "$SEEDS" ]]; then
    declare -A SEEN_SEEDS=()
    for seed in "${SEED_ARRAY[@]}"; do
        if ! [[ "$seed" =~ ^[0-9]+$ ]]; then
            echo "error: invalid numeric seed '$seed'" >&2
            exit 1
        fi
        if [[ -n "${SEEN_SEEDS[$seed]:-}" ]]; then
            echo "error: duplicate seed '$seed' would overwrite paired results" >&2
            exit 1
        fi
        SEEN_SEEDS[$seed]=1
    done
fi

# Loop for NUM_RUNS repetitions. One seed is shared by every row in a repetition,
# so methods/instances are paired within the repetition.
for i in $(seq 1 "$NUM_RUNS"); do
    echo "--- Run $i of $NUM_RUNS ---" | tee -a "$LOG_FILE"

    if [[ -n "$SEEDS" ]]; then
        CURRENT_SEED=${SEED_ARRAY[$((i - 1))]}
    else
        # Generate a nonnegative seed within the solver's signed 32-bit range.
        CURRENT_SEED=$(python3 -c 'import secrets; print(secrets.randbelow(2147483648))')
    fi
    echo "Seed: $CURRENT_SEED" | tee -a "$LOG_FILE"

    if [[ -n "$PREDICTIONS" ]]; then
        run_predictions_table "$CURRENT_SEED"
    else
        run_legacy_table "$CURRENT_SEED" "$i"
    fi

    echo "" | tee -a "$LOG_FILE"
    echo "--- End of Run $i ---" | tee -a "$LOG_FILE"
    echo "" | tee -a "$LOG_FILE"
done

echo "----------------------------------" | tee -a "$LOG_FILE"
if [[ $CAMPAIGN_STATUS -ne 0 || $SUCCESSFUL_RUNS -ne $EXPECTED_RUNS ]]; then
    echo "MCGB Algorithm Experiment FAILED: $SUCCESSFUL_RUNS/$EXPECTED_RUNS runs valid." | tee -a "$LOG_FILE" >&2
    echo "Detailed timing and error information are in: $LOG_FILE" | tee -a "$LOG_FILE" >&2
    exit 1
fi

echo "MCGB Algorithm Experiment Finished: $SUCCESSFUL_RUNS/$EXPECTED_RUNS runs valid." | tee -a "$LOG_FILE"
echo "All results and detailed timing information are in: $LOG_FILE" | tee -a "$LOG_FILE"
echo "Individual algorithm outputs are in: $RESULTS_DIR/" | tee -a "$LOG_FILE"
