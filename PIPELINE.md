# Experiment pipeline — runbook

How to run the MCGB tuning / evaluation pipeline with the current harness.
All commands assume `cd /home/cvega/iraceCarlos/MC_irace`.

---

## 1. Prerequisites

- Fixed solver source: `/home/cvega/MCwGBv7.2_VRNS` (commit `fb0e48e`, tag `v7.3-fixed`).
- irace: `/home/cvega/R/x86_64-pc-linux-gnu-library/4.1/irace/bin/irace` (4.1).
- GNU `parallel`, `python3`, `awk`, `bc`.
- One CPU per concurrent target-runner; check `nproc`.

---

## 2. Build and deploy the solver

```bash
cd /home/cvega/MCwGBv7.2_VRNS
make clean && make
cp MCGB /home/cvega/iraceCarlos/MC_irace/MCGB
md5sum MCGB /home/cvega/iraceCarlos/MC_irace/MCGB   # must match
```

Sanity check (from `MC_irace`):

```bash
./MCGB c1 762 0.4 25 3 1 | grep -E 'F\.O\.|Solution checked'
```

---

## 3. Pipeline overview

```
toTune/ALL.tune ──► ToDoIRACE.sh ──► Respaldos_S<seed>/IRACE_<inst>_<seed>.out_<tanda>.log
                         │ (irace + ILS.sh + ILS.config)
                         ▼
              extractDataPerInstanceUtil.py
                         ▼
        input_files/all_best_results_<inst>.txt
                         ▼
             run_parallel.sh + process_vrp.sh
                         ▼
        input_files/results_<inst>.csv / routes_<inst>.csv
                         ▼
        run_experiments.sh (predicted parameters, external models)
                         ▼
             predictedResultsFiles_v73/
```

---

## 4. Step 1 — choose instances and search space

- Tuning set: `toTune/ALL.tune` (one instance name per line, e.g. `c1`…`c10`).
- Search space: `ILS.config` = `RCL`, `PERT`, `IDSEQ`.
  Recommended for the next round: `ILS_reduced.config` = `RCL`, `PERT` only
  (`ILS.sh` then fixes `IDSEQ=0`). `IDSEQ` only sets the first operator sweep and
  is reshuffled afterwards, so it mostly adds noise.
- `inst/instanciac_<inst>.inst` files are generated automatically by
  `ToDoIRACE.sh`; do not edit the old `inst/instanciac.inst` anymore (removed).

> Saturated instances: c2, c7 and c10 return the same objective for every
> parameter set (see `CURRENT_STATE.md`). Decide with the advisor whether to keep
> them; until then they will not produce useful tuning labels.

---

## 5. Step 2 — pilot (always do this first)

Run a short, cheap race to prove the configuration before committing days of CPU:

```bash
rm -f irace.Rdata
MCGB_TMAX=10 \
/home/cvega/R/x86_64-pc-linux-gnu-library/4.1/irace/bin/irace \
  --seed 129 -s tune-conf -p ILS_reduced.config \
  --max-experiments 200 --parallel 4
```

- `tune-conf` points at `inst/instanciac_c1.inst`.
- `--parallel 4` runs four `ILS.sh` processes at once.
- Expect a `Best configurations` block and no `NA` costs.
- Remove `irace.Rdata` if you do not want to resume that race.

---

## 6. Step 3 — full tuning

Environment knobs (all optional):

| Variable | Default | Meaning |
|---|---|---|
| `NCORES` | 20 | seeds run in parallel (outer `parallel`) |
| `IRACE_PARALLEL` | 1 | target runners per irace process (`--parallel`) |
| `MCGB_TMAX` | 60 | runtime budget passed to MCGB by `ILS.sh` |
| `MAX_EVALS` | 2000 | `--max-experiments` per (seed, instance) |
| `TANDA` | 5 | suffix of the log file name |

**Concurrency = `NCORES × IRACE_PARALLEL` ≤ `nproc`.** Keep it constant during a
campaign. irace's parallel scheduling changes the experiment order, so results
are reproducible for a fixed `(seed, IRACE_PARALLEL)` but not across different
parallel settings.

Examples:

```bash
# 20 seeds, one evaluation each (classic)
NCORES=20 IRACE_PARALLEL=1 MCGB_TMAX=60 MAX_EVALS=2000 ./ALL.sh

# 8 seeds, four parallel evaluations each
NCORES=8 IRACE_PARALLEL=4 MCGB_TMAX=60 MAX_EVALS=2000 ./ALL.sh

# one seed only
NCORES=1 IRACE_PARALLEL=8 MCGB_TMAX=60 MAX_EVALS=2000 ./ToDoIRACE.sh 129
```

Outputs:

```
Respaldos_S<seed>/IRACE_<inst>_<seed>.out_<tanda>.log
Respaldos_S<seed>/tune-conf_<inst>
Respaldos_S<seed>/times_S<seed>.log
```

To resume an interrupted race, keep `irace.Rdata` in the working directory.

---

## 7. Step 4 — extract elite configurations

```bash
python3 extractDataPerInstanceUtil.py
```

Writes `input_files/all_best_results_<inst>.txt` for c1…c10 (edit the `seeds`
and `instances` lists inside the script if needed).

For the archived pre-fix logs:

```bash
RESPALDOS_ROOT=/home/cvega/iraceCarlos/_archive/Respaldos_pre_fix \
python3 extractDataPerInstanceUtil.py
```

---

## 8. Step 5 — re-validate the elite configurations

```bash
NCORES=10 TMAX=60 ./run_parallel.sh
```

Writes, next to each input file:

- `input_files/results_<inst>.csv` — one row per `(seed, configuration)`:
  `Seed, ConfigID, RCL, PERT, IDSEQ, FO, TransportCost, MilkRevenue,
  ExecutionTime, LongestRoute, LongestRouteStops, ShortestRoute,
  ShortestRouteStops, Routes, TotalProduction, Valid`
- `input_files/routes_<inst>.csv` — one row per route with cells, production,
  distance, milk type and truck.

Single file:

```bash
./process_vrp.sh input_files/all_best_results_c1.txt 60
```

---

## 9. Step 6 — evaluate predicted parameters

`run_experiments.sh` runs MCGB with parameters predicted by the external
XGB / Feed Forward / Merge models. **The values currently hard-coded in the
script are pre-fix predictions and must be replaced after retraining.**

```bash
# defaults to predictedResultsFiles_v73/ and mcgb_experiment_log.txt
./run_experiments.sh

# or choose explicit paths
RESULTS_DIR=predictedResultsFiles_v73 LOG_FILE=mcgb_v73.log ./run_experiments.sh
```

The script runs 10 paired seeds × 9 instances × 3 parameter sets. It uses the
same seed for all methods within a repetition, so the comparison is paired.

Summarise with `predictedResultsFiles2/extract_data.py` (adjust its input glob
for the new directory).

---

## 10. Budget guidance (important)

MCGB stops when `TMAX` is reached **or** after `TMAX/4` without a new best.
Tuning at 60 s and evaluating at 3600 s is inconsistent. Choose one:

- **Matched budget:** `MCGB_TMAX` = evaluation budget (e.g. 3600). Use
  `--parallel` and a smaller `MAX_EVALS` (e.g. 300–500) to make it affordable.
- **Two-stage:** tune at a short budget (cheap), then evaluate the top 5–10
  elites at the real budget and select on that. Report both stages.

Do not compare runs produced with different `TMAX` or different
`IRACE_PARALLEL` settings as if they were the same experiment.

---

## 11. Troubleshooting

| Symptom | Cause / fix |
|---|---|
| `Insufficient budget ... at least N` | raise `MAX_EVALS` above the printed minimum |
| `Not enough configurations` | widen the search space or lower `minNbSurvival` |
| `NA` in an `ILS.sh` result | MCGB failed or wrote no `F.O.`; check the instance name and exit status |
| `Could not open the file: Instances/...` | run from `MC_irace` (or let `ILS.sh` cd there), instance names are case-sensitive |
| Empty log / instant exit | `targetRunner` not executable (`chmod +x ILS.sh`) |
| Race resumes unexpectedly | delete `irace.Rdata` in the working directory |
| Too many processes | `NCORES × IRACE_PARALLEL` must be ≤ `nproc` |

---

## 12. Reproducibility checklist (record per campaign)

- Solver commit/tag and `md5sum MCGB`.
- `TyposRestringidos` / `Todos` values (`0/0` is the intended setting).
- Search-space file (`ILS.config` or `ILS_reduced.config`).
- `MCGB_TMAX`, `MAX_EVALS`, `TANDA`, `NCORES`, `IRACE_PARALLEL`, seed list.
- Start/end date, machine (`nproc`, load).
- irace version.

---

## 13. What changed vs. the old workflow

| Old | New |
|---|---|
| `sed -i` on one shared `inst/instanciac.inst` | one immutable `inst/instanciac_<inst>.inst` per instance |
| one fixed `tune-conf` | per-run `tune-conf_<inst>` |
| `mkdir` failed if the backup dir existed | `mkdir -p` |
| `ILS.sh` parsed all `F.O.` lines | final `F.O.` only |
| `process_vrp.sh` multi-line CSV fields | clean CSV, one row per run + route table |
| output mixed into `predictedResultsFiles2/` | versioned `predictedResultsFiles_v73/` |
| serial evaluation | `irace --parallel` + outer `parallel`, explicit concurrency budget |
| old logs in the working tree | archived under `iraceCarlos/_archive/` |
