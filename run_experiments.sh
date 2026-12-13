#!/bin/bash

# NOTE (2026-12): the parameter values below are pre-fix predictions produced
# by the XGB / Feed Forward / Merge models trained on the defective solver.
# Replace them (and ideally regenerate the models) before the next campaign.
# Outputs default to predictedResultsFiles_v73 so they never mix with the
# archived pre-fix campaign in predictedResultsFiles2/.

# Define the number of runs
NUM_RUNS=${NUM_RUNS:-10}

# Define a log file for all results
LOG_FILE=${LOG_FILE:-mcgb_experiment_log.txt}

# Define the directory to store individual prediction result files
RESULTS_DIR=${RESULTS_DIR:-predictedResultsFiles_v73}

# Create the results directory if it doesn't exist
mkdir -p "$RESULTS_DIR"

# Clear previous log file if it exists
> $LOG_FILE

echo "Starting MCGB Algorithm Experiment" | tee -a $LOG_FILE
echo "----------------------------------" | tee -a $LOG_FILE
echo "" | tee -a $LOG_FILE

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

# Loop for 10 runs
for i in $(seq 1 $NUM_RUNS); do
    echo "--- Run $i of $NUM_RUNS ---" | tee -a $LOG_FILE

    # Generate a random seed for each run
    # Using /dev/urandom for better randomness, converted to a large integer
    CURRENT_SEED=$(head /dev/urandom | tr -dc 0-9 | head -c 10)

    # --- XGB Configurations ---
    echo "--- Running XGB Configurations (Run $i) ---" | tee -a $LOG_FILE
    run_mcgb c11 "$CURRENT_SEED" 0.585260 3600 4 2 "XGB"
    run_mcgb c12 "$CURRENT_SEED" 0.596275 3600 3 2 "XGB"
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
    run_mcgb c12 "$CURRENT_SEED" 0.668439 3600 4 19 "Feed Forward"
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
    run_mcgb c12 "$CURRENT_SEED" 0.596275 3600 3 19 "Merge"
    run_mcgb c13 "$CURRENT_SEED" 0.594210 3600 4 19 "Merge"
    run_mcgb c14 "$CURRENT_SEED" 0.580117 3600 1 5 "Merge"
    run_mcgb c16 "$CURRENT_SEED" 0.594210 3600 2 1 "Merge"
    run_mcgb c18 "$CURRENT_SEED" 0.580117 3600 1 5 "Merge"
    run_mcgb c22 "$CURRENT_SEED" 0.613733 3600 1 22 "Merge"
    run_mcgb a62-DB "$CURRENT_SEED" 0.599892 7200 4 8 "Merge"
    run_mcgb a80-DB "$CURRENT_SEED" 0.580117 10800 4 14 "Merge"

    echo "" | tee -a $LOG_FILE
    echo "--- End of Run $i ---" | tee -a $LOG_FILE
    echo "" | tee -a $LOG_FILE
done

echo "----------------------------------" | tee -a $LOG_FILE
echo "MCGB Algorithm Experiment Finished." | tee -a $LOG_FILE
echo "All results and detailed timing information are in: $LOG_FILE" | tee -a $LOG_FILE
echo "Individual algorithm outputs are in: $RESULTS_DIR/" | tee -a $LOG_FILE
