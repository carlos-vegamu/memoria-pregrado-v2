#!/bin/bash
# Tune MCGB with irace for every instance listed in toTune/ALL.tune.
#
# Usage: ./ToDoIRACE.sh <irace-seed>
#   IRACE_BIN   override the irace executable
#   MAX_EVALS   irace --max-experiments (default 2000)
#   TANDA       suffix used in log names (default 5)
#   MCGB_TMAX   runtime budget handed to ILS.sh (default 60)
set -u

BASE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
seed=${1:?usage: ToDoIRACE.sh <irace-seed>}
toTune="$BASE/toTune/ALL.tune"
irace=${IRACE_BIN:-/home/cvega/R/x86_64-pc-linux-gnu-library/4.1/irace/bin/irace}
maxEvaluations=${MAX_EVALS:-2000}
tanda=${TANDA:-5}
parallel_eval=${IRACE_PARALLEL:-1}
respaldos="$BASE/Respaldos_S${seed}"
mkdir -p "$respaldos"

# One immutable instance file per tuning instance. irace reads the file named in
# trainInstancesFile, so no run mutates another run's input.
mkdir -p "$BASE/inst"
while IFS= read -r set; do
    [[ -z "$set" ]] && continue
    printf '%s\n' "$set" > "$BASE/inst/instanciac_${set}.inst"
done < "$toTune"

while IFS= read -r set; do
    [[ -z "$set" ]] && continue

    conf="$respaldos/tune-conf_${set}"
    cat > "$conf" <<EOF
execDir = "$BASE"
targetRunner = "./ILS.sh"
trainInstancesFile = "$BASE/inst/instanciac_${set}.inst"
EOF

    log_file="$respaldos/IRACE_${set}_${seed}.out_${tanda}.log"
    echo "[$(date '+%F %T')] seed=$seed instance=$set parallel=$parallel_eval -> $log_file"
    SECONDS=0
    MCGB_TMAX=${MCGB_TMAX:-60} "$irace" --seed "$seed" -s "$conf" \
        -p "$BASE/ILS.config" --max-experiments "$maxEvaluations" \
        --parallel "$parallel_eval" \
        > "$log_file" 2>&1
    status=$?
    echo "seed=$seed instance=$set status=$status seconds=$SECONDS" \
        >> "$respaldos/times_S${seed}.log"
done < "$toTune"
