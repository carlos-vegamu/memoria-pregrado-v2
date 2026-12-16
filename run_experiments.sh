#!/bin/bash

# Preferred usage: pass the table exported by the Colab pipeline.
#   instance,model,RCL,PERT,IDSEQ,TMAX
#
#   PREDICTIONS=predictedResultsFiles_v73/predicted_params.csv \
#   RESULTS_DIR=predictedResultsFiles_v73 ./run_experiments.sh
#
# Without PREDICTIONS, the script falls back to the legacy table below. Those
# numbers are pre-fix predictions produced by models trained on the defective
# solver; use them for smoke tests only. Outputs default to
# predictedResultsFiles_v73 so they never mix with the archived pre-fix
# campaign in predictedResultsFiles2/.

BASE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
cd "$BASE" || exit 1

# Define the number of runs (defaults to the SEEDS list length, or 10)
NUM_RUNS=${NUM_RUNS:-}

# Optional fixed seed list, e.g. SEEDS="129 137 279". When empty, one random
# seed is generated per repetition and written to the log.
SEEDS=${SEEDS:-}

# Define a log file for all results
LOG_FILE=${LOG_FILE:-mcgb_experiment_log.txt}

# Define the directory to store individual prediction result files
RESULTS_DIR=${RESULTS_DIR:-predictedResultsFiles_v73}

# Optional predictions table exported by the Colab pipeline:
#   instance,model,RCL,PERT,IDSEQ,TMAX
# If unset, the legacy hard-coded (pre-fix) table below is used.
PREDICTIONS=${PREDICTIONS:-}

# Create the results directory if it doesn't exist
mkdir -p "$RESULTS_DIR"

# Clear previous log file if it exists
> "$LOG_FILE"

echo "Starting MCGB Algorithm Experiment" | tee -a "$LOG_FILE"
echo "----------------------------------" | tee -a "$LOG_FILE"
echo "" | tee -a "$LOG_FILE"

# Function to run MCGB and log results
run_mcgb() {
    local config_name=$1
    local seed=$2
    local param3=$3
    local param4=$4
    local param5=$5
    local param6=$6
    local algorithm_type=$7 # e.g., "XGB", "Feed Forward", "Merge"

    # Define the full path for the output file
    local output_file="${RESULTS_DIR}/results_${config_name}_seed_${seed}_${algorithm_type}.txt"

    echo "Running $algorithm_type MCGB with config: $config_name, seed: $seed" | tee -a $LOG_FILE
    echo "Command: ./MCGB $config_name $seed $param3 $param4 $param5 $param6" | tee -a $LOG_FILE

    # Use /usr/bin/time -v to get detailed timing information
    # Redirect stderr of /usr/bin/time to the log file, stdout of MCGB to the specified results file in the new directory
    # Capture the exit status of MCGB
    local start_time=$(date +%s.%N)
    /usr/bin/time -v ./MCGB "$config_name" "$seed" "$param3" "$param4" "$param5" "$param6" 2>> "$LOG_FILE" > "$output_file"
    local mcgb_exit_status=$?
    local end_time=$(date +%s.%N)
    local total_real_time=$(echo "$end_time - $start_time" | bc)


    echo "MCGB Exit Status: $mcgb_exit_status" | tee -a $LOG_FILE
    echo "Total Real Time for this run: $total_real_time seconds" | tee -a $LOG_FILE
    echo "Output saved to: $output_file" | tee -a $LOG_FILE
    echo "----------------------------------" | tee -a $LOG_FILE
    echo "" | tee -a $LOG_FILE

    # --- CONVERGENCE TIME FEATURE (COMMENTED OUT FOR NOW) ---
    # If MCGB outputs convergence time to stdout in a specific format, you'd parse it here.
    # Example (assuming it prints "Convergence Time: X.Y"):
    # CONVERGENCE_TIME=$(grep "Convergence Time:" "$output_file" | awk '{print $3}')
    # if [ -n "$CONVERGENCE_TIME" ]; then
    #     echo "Convergence Time: $CONVERGENCE_TIME seconds" | tee -a $LOG_FILE
    # fi
    # echo "----------------------------------" | tee -a $LOG_FILE
    # echo "" | tee -a $LOG_FILE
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
            echo "WARNING: malformed predictions row for '$instance'; expected instance,model,RCL,PERT,IDSEQ,TMAX" | tee -a "$LOG_FILE" >&2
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
    if [[ -f ./validate_predictions.py ]]; then
        python3 ./validate_predictions.py "$PREDICTIONS" || exit 1
    fi
    echo "Using predictions from: $PREDICTIONS" | tee -a "$LOG_FILE"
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

# Loop for NUM_RUNS repetitions. One seed is shared by every row in a repetition,
# so methods/instances are paired within the repetition.
for i in $(seq 1 "$NUM_RUNS"); do
    echo "--- Run $i of $NUM_RUNS ---" | tee -a "$LOG_FILE"

    if [[ -n "$SEEDS" ]]; then
        CURRENT_SEED=${SEED_ARRAY[$((i - 1))]}
    else
        # Generate a random seed for each run
        # Using /dev/urandom for better randomness, converted to a large integer
        CURRENT_SEED=$(head /dev/urandom | tr -dc 0-9 | head -c 10)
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

echo "----------------------------------" | tee -a $LOG_FILE
echo "MCGB Algorithm Experiment Finished." | tee -a $LOG_FILE
echo "All results and detailed timing information are in: $LOG_FILE" | tee -a $LOG_FILE
echo "Individual algorithm outputs are in: $RESULTS_DIR/" | tee -a $LOG_FILE
