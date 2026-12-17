#!/bin/bash
# irace target runner.
#
# irace calls: targetRunner configID instanceID seed instanceName [paramName value]...
#   $1 config ID, $2 instance ID, $3 seed, $4 instance name
#   $5/RCL  $6/RCL value  $7/PERT  $8/PERT value  $9/IDSEQ  $10/IDSEQ value
#
# Prints "<cost> <elapsed_seconds>" on stdout.
set -u

BASE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
cd "$BASE" || exit 1

seed=$3
instance=$4
RCL=$6
PERT=${8:-3}
IDSEQ=${10:-0}
TMAX=${MCGB_TMAX:-1800}

resultFile=$(mktemp)
trap 'rm -f "$resultFile"' EXIT

start_time=$(date +%s.%N)
./MCGB "$instance" "$seed" "$RCL" "$TMAX" "$PERT" "$IDSEQ" > "$resultFile" 2>&1
status=$?
end_time=$(date +%s.%N)
elapsed=$(awk -v a="$start_time" -v b="$end_time" 'BEGIN { printf "%.6f", b - a }')

# Final objective value only: MCGB prints F.O. every time the incumbent improves.
FO=$(grep -oE 'F\.O\. = -?[0-9.]+' "$resultFile" | tail -n 1 | awk '{print $3}')

# The solver currently prints "Solution checked!" even after some consistency
# errors, so require both the completion marker and an error-free log.
if [[ $status -ne 0 || -z "$FO" ]] \
    || ! grep -q 'Solution checked!' "$resultFile" \
    || grep -qE 'ERROR|No se recoge toda la leche|no es visitada!|FUE VISITADA MAS DE UNA VEZ' "$resultFile"; then
    echo "NA $elapsed"
    exit 0
fi

# irace MINIMIZES the value returned by the target runner. MCGB's F.O. is profit
# (milk revenue - transport cost), so it must be negated to make irace maximize it.
COST=$(awk -v f="$FO" 'BEGIN { printf "%.6f", -f }')
echo "$COST $elapsed"
