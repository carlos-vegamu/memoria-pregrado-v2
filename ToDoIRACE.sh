#!/bin/bash
# Tune MCGB with irace for every instance listed in toTune/ALL.tune.
#
# Usage: ./ToDoIRACE.sh <irace-seed>
#   IRACE_BIN     override the irace executable
#   IRACE_CONFIG  parameter (search-space) file (default ILS.config)
#   MAX_EVALS     irace --max-experiments (default 300)
#   TANDA         suffix used in log names (default 5)
#   MCGB_TMAX     runtime budget handed to ILS.sh (default 1800)
set -u

BASE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
cd "$BASE" || exit 1
seed=${1:?usage: ToDoIRACE.sh <irace-seed>}
toTune="$BASE/toTune/ALL.tune"
irace=${IRACE_BIN:-/home/cvega/R/x86_64-pc-linux-gnu-library/4.1/irace/bin/irace}
paramFile=${IRACE_CONFIG:-$BASE/ILS.config}
maxEvaluations=${MAX_EVALS:-300}
tanda=${TANDA:-5}
parallel_eval=${IRACE_PARALLEL:-1}
respaldos="$BASE/Respaldos_S${seed}"
overall_status=0
mkdir -p "$respaldos"

if [[ ! -r "$paramFile" ]]; then
    echo "error: parameter file not found: $paramFile" >&2
    exit 1
fi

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
    # One log/checkpoint file per (seed, instance). A single shared
    # ./irace.Rdata is unsafe here: seeds and instances run concurrently from
    # the same cwd.
    rdata_file="$respaldos/irace_${set}_${seed}.Rdata"

    echo "[$(date '+%F %T')] seed=$seed instance=$set parallel=$parallel_eval params=$paramFile -> $log_file"
    SECONDS=0
    MCGB_TMAX=${MCGB_TMAX:-1800} "$irace" --seed "$seed" -s "$conf" \
        -p "$paramFile" -l "$rdata_file" \
        --max-experiments "$maxEvaluations" \
        --parallel "$parallel_eval" \
        > "$log_file" 2>&1
    status=$?
    if [[ $status -ne 0 ]]; then
        overall_status=1
        echo "ERROR: irace failed for seed=$seed instance=$set status=$status" >&2
    fi
    echo "seed=$seed instance=$set status=$status seconds=$SECONDS" \
        >> "$respaldos/times_S${seed}.log"
done < "$toTune"

exit "$overall_status"
