#!/bin/bash
# Run irace tuning for every seed in parallel.
#
# Each seed writes its own Respaldos_S<seed>/ directory and times log, so the
# only shared state is read-only input (the scripts and instance files).
set -u

ncores=${NCORES:-20}
seedList="129 137 279 672 195 666 429 762 821 483 999 729 318 349 287 241 476 555 581 573"

parallel -j "$ncores" bash ./ToDoIRACE.sh {} ::: ${seedList}
