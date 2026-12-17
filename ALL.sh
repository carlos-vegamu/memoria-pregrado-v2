#!/bin/bash
# Run irace tuning for every seed in parallel.
#
# Concurrency budget = NCORES * IRACE_PARALLEL target-runner processes.
# Keep NCORES * IRACE_PARALLEL <= number of available CPUs (nproc).
#
# Examples:
#   NCORES=20 IRACE_PARALLEL=1 ./ALL.sh     # 20 seeds, 1 evaluation each
#   NCORES=8  IRACE_PARALLEL=4 ./ALL.sh     # 8 seeds x 4 parallel evaluations
set -u

BASE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
cd "$BASE" || exit 1

ncores=${NCORES:-20}
export IRACE_PARALLEL=${IRACE_PARALLEL:-1}
seedList="129 137 279 672 195 666 429 762 821 483 999 729 318 349 287 241 476 555 581 573"

echo "seeds=$(echo $seedList | wc -w) NCORES=$ncores IRACE_PARALLEL=$IRACE_PARALLEL total_concurrency=$((ncores * IRACE_PARALLEL)) IRACE_CONFIG=${IRACE_CONFIG:-ILS.config} MCGB_TMAX=${MCGB_TMAX:-1800} MAX_EVALS=${MAX_EVALS:-300}"

parallel -j "$ncores" bash ./ToDoIRACE.sh {} ::: ${seedList}
status=$?
if [[ $status -ne 0 ]]; then
    echo "ERROR: one or more tuning seeds failed (parallel status=$status)." >&2
fi
exit "$status"
