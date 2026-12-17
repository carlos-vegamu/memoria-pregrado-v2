# Experiment pipeline — runbook

_Last verified: 2026-12-17 against `MCwGBv7.2_VRNS` @ `c7388d9` (tag `v7.4-fixed`),
deployed `MCGB` md5 `464a02cea4c3ccd0b639024e747e0267`, irace `4.1.ef8598f`, 32 CPUs._

This runbook is the contract between three things:

1. the tuning harness in this directory,
2. the ML notebooks in `notebooks/` (the source of truth, executable in Google Colab),
3. the evaluation harness that compares the predicted parameters.

It is written for a human running a campaign **and** for an agent that needs to
execute or audit it. Every stage states its inputs, outputs and a cheap check.

All commands assume:

```bash
cd /home/cvega/iraceCarlos/MC_irace
```

## Prerequisites (check once)

| Tool | Expected |
|---|---|
| irace | `/home/cvega/R/x86_64-pc-linux-gnu-library/4.1/irace/bin/irace` (`4.1.ef8598f`) |
| GNU `parallel` | `/usr/bin/parallel` |
| Python | `python3` with the standard library (`validate_predictions.py`, extractors) |
| Shell tools | `awk`, `bc`, `/usr/bin/time`, `grep`, `sed` |
| Solver source | `/home/cvega/MCwGBv7.2_VRNS` at `c7388d9` / `v7.4-fixed` |
| CPUs | `nproc` (32 on this machine); concurrency must fit |

---

## 0. The mental model (read this first)

```
tune on c-family training set  ──►  keep elite configs  ──►  re-score elites at budget B
                                                    │
                                                    ▼
                                      features + labels in Colab
                                      (feature engineering → models)
                                                    │
                                                    ▼
                                      predicted_params.csv
                                                    │
                                                    ▼
                          evaluate on unseen instances (c11,c13,c14,c16,c18,c22,
                          a62-DB, a80-DB) with the same budget policy
                                                    │
                                                    ▼
                                    paired comparison against baselines
```

Two different instance sets are involved. Do not mix them up:

| Set | Instances | Purpose |
|---|---|---|
| Tuning / labels | `c1,c3,c4,c5,c6,c8,c9,c12,c15,c50-DB,c75-DB,a55-DB,a61-DB` (`toTune/ALL.tune`) | irace searches for good `RCL`/`PERT`/`IDSEQ`; saturated `c2,c7,c10` removed; `c12`, `a55-DB`, `a61-DB` added |
| Evaluation | `c11,c13,c14,c16,c18,c22,a62-DB,a80-DB` | the learned model proposes parameters for instances it did not train on |

The Colab pipeline must train on the first set and emit predictions for the
second set. That is the whole point of the exercise: **generalisation to unseen
instances**, not re-fitting the tuning instances.

### 0.1 The objective sign is easy to get wrong

`MCGB` prints `F.O. = INGRESO_LECHE − COSTO_TPTE`, which is **profit**: higher is
better. irace **minimises** the value returned by the target runner. Therefore
`ILS.sh` returns `-F.O.`. Consequences:

- A smaller (more negative) target-runner value is better.
- The `mean value` shown in irace logs is negative; that is expected.
- The `F.O.` printed by `MCGB` and the `FO` column in `results_*.csv` stay
  positive profit.
- Never "fix" the negative mean by dropping the minus sign: that would make
  irace select the worst configurations.

### 0.2 Command map

| Stage | Command (details below) | Main output |
|---|---|---|
| Build | `make clean && make` in the solver repo | `MCGB` with matching md5 |
| Pilot | `irace ... -p ILS.config --max-experiments 200` | proof that the harness works |
| Tune | `IRACE_CONFIG=... ./ALL.sh` | `Respaldos_S<seed>/IRACE_*.log` |
| Extract | `python3 extractDataPerInstanceUtil.py` | `input_files/all_best_results_*.txt` |
| Re-score | `NCORES=10 TMAX=B ./run_parallel.sh` | `input_files/results_*.csv`, `routes_*.csv` |
| Learn (Colab) | notebook | `predicted_params.csv` |
| Evaluate | `PREDICTIONS=... ./run_experiments.sh` | `predictedResultsFiles_v74/*` |
| Summarise | `python3 predictedResultsFiles2/extract_data.py <dir>` | `summary_sorted.txt` |

---

## 1. Before spending CPU: choose the experimental design

Record these choices before the first run; they go into the reproducibility
manifest in §11.

| Decision | Sensible default | Where it lives |
|---|---|---|
| Tuning instances | `c1,c3,c4,c5,c6,c8,c9,c12,c15,c50-DB,c75-DB,a55-DB,a61-DB` | `toTune/ALL.tune` |
| Search space | `ILS.config` (`RCL`, `PERT`, `IDSEQ`) | `IRACE_CONFIG` |
| Protocol | **Matched budget** for candidate generation, labelling, and evaluation | this section and §9 |
| Tuning budget | **1800 CPU s**, uniform for every instance | `MCGB_TMAX` |
| Labelling budget `B` | **1800 CPU s**, identical to tuning | `TMAX` in stage 4 |
| Evaluation instances | the 8 listed above | predictions CSV |
| Evaluation budget | **1800 CPU s**, uniform for every instance/model | `TMAX` column |
| Tuning seeds | 20 seeds in `ALL.sh` | `ALL.sh` |
| Evaluation seeds | a fixed list of 10 | `SEEDS` |

Resolved design choices (see `CURRENT_STATE.md`):

- **`IDSEQ` is tuned.** As of solver `v7.4-fixed`, its operator order persists for
  the whole run. `ILS.config` is the only supported search-space file; the former
  reduced RCL+PERT configuration was removed because its rationale was obsolete.
- **Saturated instances**: `c2`, `c7`, `c10` returned the same objective for every
  parameter set in screening. They have been dropped from training and replaced
  by `c15`, `c50-DB`, `c75-DB`, `c12`, `a55-DB` and `a61-DB`. `c12` is therefore
  no longer held out. The tuning list is kept in sync across `toTune/ALL.tune`,
  the `INSTANCES` list in `extractDataPerInstanceUtil.py` and `inst/`.
  `input_files/` is generated only after a complete fresh campaign.

---

## 2. Build and deploy the solver

Only needed when the solver source changes.

```bash
cd /home/cvega/MCwGBv7.2_VRNS
git status --short                 # should be clean
make clean && make
cp MCGB /home/cvega/iraceCarlos/MC_irace/MCGB
md5sum MCGB /home/cvega/iraceCarlos/MC_irace/MCGB   # hashes must match
```

Sanity checks (from this directory):

```bash
./MCGB                                            # usage, exit code 1
./MCGB c1 762 0.4 25 3 1 | grep -E 'F\.O\.|Solution checked'
```

Expect an `F.O.` line and `Solution checked!`; the exact profit can vary slightly
with the time-based stopping rule. Record the md5 in the campaign manifest.

---

## 3. Stage 1 — pilot the tuning configuration

Always run this before a multi-day campaign. It proves that irace, the target
runner, the instance file and the parameter file all work together.

```bash
rm -f irace_pilot.Rdata
MCGB_TMAX=10 \
/home/cvega/R/x86_64-pc-linux-gnu-library/4.1/irace/bin/irace \
  --seed 129 -s tune-conf -p ILS.config \
  -l irace_pilot.Rdata \
  --max-experiments 200 --parallel 4
rm -f irace_pilot.Rdata
```

- `tune-conf` points at `inst/instanciac_c1.inst`. That file is created by
  `ToDoIRACE.sh`; create it manually if it is missing.
- `--parallel 4` runs four `ILS.sh`/`MCGB` processes at once.
- Expect a `Best configurations` block, non-empty elite parameters, and no `NA`
  **costs**. `NA` in the `rho`, `KenW` or `Qvar` columns is normal statistics,
  not a failed run.
- This pilot is deliberately one instance and a tiny budget. It is not a result.

If irace reports `Insufficient budget ... at least N`, raise `--max-experiments`
above the printed minimum. The full-space pilot was verified with 200 experiments
on 2026-12-17 (290 seconds wall time, four workers, `MCGB_TMAX=10`).

---

## 4. Stage 2 — full tuning

`ALL.sh` launches one `ToDoIRACE.sh` per seed. Each `ToDoIRACE.sh` races every
instance in `toTune/ALL.tune` and writes one log per `(seed, instance)`.

Environment knobs:

| Variable | Default | Meaning |
|---|---|---|
| `NCORES` | 20 | parallel seeds (outer GNU `parallel`) |
| `IRACE_PARALLEL` | 1 | target runners per irace process (`--parallel`) |
| `IRACE_CONFIG` | `ILS.config` | full `RCL`/`PERT`/`IDSEQ` search space; keep fixed within a campaign |
| `MCGB_TMAX` | 1800 | matched CPU-second budget passed to `MCGB` by `ILS.sh` |
| `MAX_EVALS` | 300 | `--max-experiments` per `(seed, instance)` |
| `TANDA` | 5 | suffix in log names; keep it fixed within a campaign |

**Concurrency = `NCORES × IRACE_PARALLEL` must be ≤ `nproc`.** Keep it constant
during a campaign. irace's parallel scheduling changes experiment order, so a
campaign is reproducible for a fixed `(seed, IRACE_PARALLEL)` but not across
different parallel settings.

Examples:

```bash
# 20 seeds, one evaluation each, full search space
IRACE_CONFIG=ILS.config \
NCORES=20 IRACE_PARALLEL=1 MCGB_TMAX=1800 MAX_EVALS=300 ./ALL.sh

# 8 seeds, four parallel evaluations each
IRACE_CONFIG=ILS.config \
NCORES=8 IRACE_PARALLEL=4 MCGB_TMAX=1800 MAX_EVALS=300 ./ALL.sh

# one seed only
IRACE_CONFIG=ILS.config \
NCORES=1 IRACE_PARALLEL=8 MCGB_TMAX=1800 MAX_EVALS=300 ./ToDoIRACE.sh 129
```

Outputs:

```
Respaldos_S<seed>/IRACE_<inst>_<seed>.out_<tanda>.log
Respaldos_S<seed>/tune-conf_<inst>
Respaldos_S<seed>/irace_<inst>_<seed>.Rdata
Respaldos_S<seed>/times_S<seed>.log
```

### 4.1 If a race is interrupted

irace writes a per-race checkpoint
`Respaldos_S<seed>/irace_<inst>_<seed>.Rdata` after each iteration. Those files
are kept for provenance and post-mortem inspection. **Do not rely on irace 4.1
recovery:** `--recovery-file` is broken in this build (it calls
`RaceState$recover()` without its `scenario` argument and dies with
`argument "scenario" is missing`). Treat a race as atomic. If one is
interrupted, rerun that `(seed, instance)` with the same settings and a fresh
`TANDA` (or a new seed), and note the replacement in the manifest.

The old shared `./irace.Rdata` from earlier campaigns is not used anymore;
remove it if it is still lying around.

### 4.2 How long will it take?

Measure the pilot first, then estimate:

```
wall time ≈ seeds × instances × MAX_EVALS × average_seconds_per_eval
            ─────────────────────────────────────────────────────────────
                            NCORES × IRACE_PARALLEL
```

`MCGB` stops at `TMAX` CPU seconds **or** after `TMAX/4` CPU seconds without a
new best, so the average is usually below `TMAX`. The budget in §9 is the part
that most often makes campaigns unaffordable; do the arithmetic before launching.

---

## 5. Stage 3 — extract the elite configurations

```bash
python3 extractDataPerInstanceUtil.py
```

Writes `input_files/all_best_results_<inst>.txt` for the instances in the
script's `INSTANCES` list. `SEEDS` and `INSTANCES` must match `ALL.sh` and
`toTune/ALL.tune`.

- Supports the full `ILS.config` layout: `RCL`, `PERT`, `IDSEQ`.
- Keeps the top 3 elites per log by default. Set `TOP_N=10 python3 ...` if the
  ML stage needs more labelled configurations (stage 4 will then re-score more).
- Requires every expected seed directory and exactly one log per seed/instance.
  It rejects incomplete logs, positive pre-fix objective means, and mixed TANDA
  variants before replacing any extracted file. `ALLOW_MULTIPLE_TANDA=1` is an
  explicit archive-inspection override, not a production-campaign setting.
- The `+ mean value` is the negated profit; `N/A` means that elite was never the
  best-so-far during the race. `N/A` does **not** prevent revalidation.
- Output replacement is atomic per file, and all input validation completes
  before extraction begins writing. Generated elite files are git-ignored.

Check:

```bash
head input_files/all_best_results_c1.txt
grep 'mean value' Respaldos_S129/IRACE_c1_129.out_5.log | tail -1
```

You should see `Results from Seed ...` followed by `RCL ... PERT ...` lines, and
the new-log mean value must be **negative** (post-fix `ILS.sh`). If it is
positive, the target runner is still returning raw profit and irace is
minimising it; stop and fix `ILS.sh` before using the labels.

Archived pre-fix logs and the seven quarantined elite files under
`_archive/MC_irace_pre_fix_elites_2026-12-17/` are reference only. The extractor
intentionally rejects their positive means; never use them as post-fix labels.

---

## 6. Stage 4 — re-score the elites at the real budget

The selected matched protocol uses `TMAX=B=1800`, identical to tuning and
evaluation. The default `run_parallel.sh` globs every extracted file:

```bash
NCORES=10 TMAX=1800 ./run_parallel.sh
```

You can also pass explicit files:

```bash
./run_parallel.sh input_files/all_best_results_c1.txt input_files/all_best_results_c3.txt
```

Single file:

```bash
./process_vrp.sh input_files/all_best_results_c1.txt 1800
```

Outputs next to each input file:

- `input_files/results_<inst>.csv` — one row per `(seed, configuration)`:
  `Seed, ConfigID, RCL, PERT, IDSEQ, FO, TransportCost, MilkRevenue,
  ExecutionTime, LongestRoute, LongestRouteStops, ShortestRoute,
  ShortestRouteStops, Routes, TotalProduction, Valid`
- `input_files/routes_<inst>.csv` — one row per route with cells, production,
  distance, milk type and truck.

Every promoted row has `Valid=TRUE`, and `FO` is the positive profit reported by
`MCGB`. Solver/parser failure makes the whole input file fail; partial CSVs are
not promoted. Per-route `TotalDistance` is parsed from `Muestra Ruta Ordenada`,
not from the solver's cumulative `Ruta: ... totalDistance` field. The parser also
rejects consistency-error text even though this solver always prints
`Solution checked!`.

> `run_parallel.sh` applies one `TMAX` to all files it is given. If you need
> different budgets per instance, call `process_vrp.sh` once per file with the
> right second argument.

---

## 7. Stage 5 — feature engineering and model training (Google Colab)

The notebooks in `notebooks/` are the **source of truth** for this stage:
`DatasetTesis.ipynb`, `XGB_thesis.ipynb`, and `Neural_Network_thesis.ipynb`.
They may be executed in Colab, but their repository versions define the current
methodology. Stage 5 is under review and is **not ready for the new campaign**:
the notebooks currently use random row splits and do not export the required
`predicted_params.csv` or a complete Merge pipeline. Do not treat their current
random-split metrics as evidence of generalisation to unseen instances.

After fresh stage-4 labels exist, upload them with the `Instances/` files, run
the notebooks, and add/complete the export contract below before stage 6. The
notebook improvements and baseline design are deliberately deferred to a
separate ML-focused session; see `ML_FOLLOWUP_PROMPT.md`. No old notebook output
is valid for the fixed solver.

### 7.1 Inputs the notebook must receive

Upload from this machine:

- `input_files/results_*.csv` and `input_files/routes_*.csv` from stage 4
  (post-fix labels, at budget `B`; this includes the `a55-DB`/`a61-DB` instances).
- `input_files/all_best_results_*.txt` if you want the elite configuration
  identity alongside the measured performance.
- `Instances/instancia*.mcgb` for the feature engineering of the training
  instances **and** the 8 evaluation instances listed in §0.

The results/routes CSVs contain the **re-scored elites** (top 3 per log/TANDA,
per seed, unless you used `TOP_N`), not every configuration irace evaluated.
They are a small, biased sample of the search space. If the model needs more
labelled configurations, raise `TOP_N` (and re-run stage 4) or run a separate
labelled design, and say clearly what the labels represent.

Do **not** train on `predictedResultsFiles2/`: it is the clean *pre-fix*
campaign and its labels do not describe the fixed solver. It is useful only as
a "before" reference.

### 7.2 Features

Two levels are useful:

- **Instance features** (available for an unseen instance before solving it):
  number of farms, number of trucks, capacity, total demand,
  capacity/demand, counts of farm types A/B/C, distance-matrix summaries
  (min/mean/max), and similar structural descriptors.
- **Run features** (from the CSVs): `RCL`, `PERT`, `IDSEQ`, `FO`,
  `TransportCost`, `MilkRevenue`, `Routes`, `TotalProduction`,
  `LongestRoute(Stops)`, `ShortestRoute(Stops)`.

Training rows can use both levels. **Inference rows for a new instance may use
only instance features.** Do not feed `FO`, route counts, or the parameters you
are trying to predict back into the model for that same instance: that is
label leakage and will produce optimistic results that do not survive the
evaluation stage.

### 7.3 Training and validation status

The current notebook implementations remain authoritative while their methodology
is reviewed. In particular, `XGB_thesis.ipynb` and `Neural_Network_thesis.ipynb`
currently call `train_test_split` on rows. This is recorded as a known limitation,
not silently replaced by runbook pseudocode. A later ML session must address
instance-grouped validation, repeated-run aggregation, final retraining, Merge
definition/integration, leakage checks, and a non-ML baseline before final claims
are made.

For any eventual export, clip/round `RCL ∈ [0.2, 1.0]`, `PERT ∈ {1,2,3,4}`, and
`IDSEQ ∈ [0,23]`. `TMAX` is an experimental-design choice, not a model output.

### 7.4 Output contract

Export one CSV with exactly this header. Excerpt only — the full file has one
row per instance × model:

```csv
instance,model,RCL,PERT,IDSEQ,TMAX
c11,XGB,0.585260,4,2,1800
c11,Feed Forward,0.668439,2,5,1800
c11,Merge,0.585260,4,5,1800
```

Rules:

- `instance` must match `Instances/instancia<instance>.mcgb`
  (e.g. `c11` → `Instances/instanciac11.mcgb`, `a62-DB` →
  `Instances/instanciaa62-DB.mcgb`).
- `model` must be exactly `XGB`, `Feed Forward` or `Merge` (the space is part
  of the output filenames).
- `TMAX` is the CPU-second budget for the evaluation run. The selected matched
  protocol uses **1800 for every evaluation instance and model**, identical to
  tuning and labelling. Do not use the legacy 3600/7200/10800 policy in this campaign.
- The full campaign has 8 instances × 3 models = 24 rows. Missing or duplicate
  `(instance, model)` rows are pipeline errors, not "the model had no output".
- Keep the file, the notebook version and the model seed under version control
  in the campaign directory.

### 7.5 Validate the export before running experiments

Copy the CSV into the campaign directory, for example
`predictedResultsFiles_v74/predicted_params.csv`, then:

```bash
python3 validate_predictions.py predictedResultsFiles_v74/predicted_params.csv
```

Expected: `OK: 24 rows, 8 instances, 3 models`. The validator requires exactly
this held-out instance set and row count, all three models per instance, no
extras or duplicates, and finite in-range numeric parameters. Empty, partial,
and training-instance tables are rejected.

---

## 8. Stage 6 — evaluate the predicted parameters

### 8.1 Run the campaign

```bash
PREDICTIONS=predictedResultsFiles_v74/predicted_params.csv \
RESULTS_DIR=predictedResultsFiles_v74 \
LOG_FILE=predictedResultsFiles_v74/mcgb_experiment_log.txt \
SEEDS="129 137 279 672 195 666 429 762 821 483" \
NUM_RUNS=10 \
./run_experiments.sh
```

- One seed is shared by all rows in a repetition, so methods are paired.
- `SEEDS` is optional. If omitted, a random seed is generated per repetition
  and written to the log; the filenames also contain it. Supply a fixed list
  when you need the campaign to be exactly reproducible.
- `run_experiments.sh` is **serial**. The eight-instance/three-model/ten-seed
  design at uniform `TMAX=1800` has a **120 CPU-hour maximum (5 days)**. The
  `TMAX/4` stagnation rule gives a rough 30 CPU-hour lower-scale estimate, not a
  guarantee. Split only with a recorded seed list and fresh output directories.
  Do not oversubscribe CPUs.
- `PREDICTIONS` is required. The old hard-coded pre-fix table is available only
  for an explicit smoke test with `ALLOW_LEGACY=1`; never report it as a result.
- Invalid runs are rejected, existing result files are not overwritten, and any
  failure makes the campaign exit nonzero with a `valid/total` summary.

Outputs: one `results_<instance>_seed_<seed>_<model>.txt` per run under
`RESULTS_DIR`, plus the log. Each file must contain `F.O.` and
`Solution checked!`.

### 8.2 Summarise

```bash
python3 predictedResultsFiles2/extract_data.py predictedResultsFiles_v74
```

Writes `predictedResultsFiles_v74/summary_sorted.txt` with
`instance,seed,type,F.O_value` (the `type` column is the model name). The script
only extracts `F.O.`; paired statistics (mean/median by instance and model,
paired differences, confidence intervals) are analysis work, not something the
extractor computes for you. **Higher `F.O.` is better** in these outputs; the
negation applies only to what irace sees during tuning.

Checks before interpreting:

- 24 output files per seed, **240 for 10 seeds**.
- Every file passed `parse_mcgb_output.py --check-only`; no instance/model is missing.
- The seed set in the log matches the one in the filenames.
- No run used the legacy pre-fix parameter table.

---

## 9. Budget guidance (important)

`MCGB` stops when either condition is reached (both use CPU time via `clock()`):

1. total run time exceeds `TMAX`; or
2. `TMAX/4` seconds have passed without a new best solution.

**Selected protocol (2026-12-17): matched, uniform `TMAX=1800` CPU seconds.**
Candidate generation in irace, stage-4 elite labels, and every final evaluation
row all use 1800 seconds for every instance. `MAX_EVALS=300` limits the cost of
the full `RCL × PERT × IDSEQ` search. This removes short-budget candidate
selection bias at the cost of fewer configurations and a longer campaign.
At this budget the stagnation interval is 450 CPU seconds.

Planning estimates, not guarantees:

- Tuning 20 seeds × 13 instances × 300 evaluations with 20 outer workers:
  approximately 20.3 days at the stagnation-scale average, 81.25 days at the
  full-budget maximum.
- Re-scoring 780 elites with ten workers: approximately 9.75–39 hours.
- Final evaluation (240 serial runs): approximately 30–120 hours.

The legacy 3600/7200/10800 evaluation policy and the 60-second two-stage tuning
protocol do **not** belong to this campaign. Never compare runs produced with
different `TMAX`, different `IRACE_PARALLEL`, or different objective signs as if
they were the same experiment.

---

## 10. Troubleshooting

| Symptom | Cause / fix |
|---|---|
| `Insufficient budget ... at least N` | raise `MAX_EVALS` above the printed minimum |
| `Stopped because there is not enough budget left ...` | usually a **normal** end-of-race message; check that a `Best configurations` block follows it |
| `Not enough configurations` | widen the search space or lower `minSurvival` |
| `NA` cost from `ILS.sh` | `MCGB` failed, printed no `F.O.`, lacked its completion marker, or emitted consistency-error text; inspect its output |
| `Could not open the file: Instances/...` | wrong instance name; the solver expects `Instances/instancia<name>.mcgb` (case-sensitive) |
| Empty log / instant exit | `ILS.sh` not executable (`chmod +x ILS.sh`) or `IRACE_CONFIG` file missing |
| Interrupted race | irace 4.1 recovery is broken; rerun that `(seed, instance)` with a fresh `TANDA`, and remove stale `./irace.Rdata` from old campaigns |
| Too many processes / machine crawls | keep `NCORES × IRACE_PARALLEL ≤ nproc`; reduce one of them |
| `No input_files/all_best_results_*.txt` | run stage 3 first, or pass explicit files to `run_parallel.sh` |
| `predictions file not found` | the `PREDICTIONS` path is wrong; run from this directory or use an absolute path |
| `INVALID predictions table` | fix the header/instance/model/ranges reported by `validate_predictions.py` |
| `mean value` is negative | correct: `ILS.sh` negates profit because irace minimises; do not change it |
| Old result files mixed into a new summary | keep `TANDA` fixed, and use a fresh `RESULTS_DIR` per campaign |

---

## 11. Reproducibility manifest (fill once per campaign)

- Solver commit/tag and `md5sum MCGB`.
- irace version, R version, OS, `nproc`, machine load during the campaign.
- `TyposRestringidos` / `Todos` values (`0/0` is the intended setting).
- Search-space file (`ILS.config`, including `IDSEQ`).
- Tuning set (`toTune/ALL.tune`) and whether saturated instances were dropped.
- `MCGB_TMAX`, `MAX_EVALS`, `TANDA`, `NCORES`, `IRACE_PARALLEL`, tuning seed list.
- Stage 4 `TMAX` (the labelling budget `B`).
- Evaluation seeds (the `SEEDS` list) and the `TMAX` policy per instance class.
- `predicted_params.csv` md5, notebook link/commit, model seeds, hyperparameters,
  feature list and train/test split.
- Start/end date and the exact commands used.
- Any excluded instance or failed run, with the reason.

---

## 12. What changed vs. the old workflow

| Old | New |
|---|---|
| `ILS.sh` returned positive `F.O.` | returns `-F.O.`, so irace maximises profit instead of minimising it |
| `sed -i` on one shared `inst/instanciac.inst` | one immutable `inst/instanciac_<inst>.inst` per instance |
| one fixed `tune-conf` | per-run `tune-conf_<inst>` |
| Obsolete reduced search space | `ILS.config` tunes `RCL`, `PERT`, and persistent `IDSEQ` |
| one shared `irace.Rdata` overwritten by concurrent races | one `irace_<inst>_<seed>.Rdata` per race (checkpoint/provenance; 4.1 recovery itself is broken) |
| `mkdir` failed if the backup dir existed | `mkdir -p` |
| `ILS.sh` parsed all `F.O.` lines | final `F.O.` only, then negated for irace |
| `process_vrp.sh` multi-line CSV fields | clean CSV, one row per run + route table |
| Extractors accepted partial/mixed/pre-fix logs | completed full-layout logs are required and validated before atomic output |
| output mixed into `predictedResultsFiles2/` | versioned `predictedResultsFiles_v74/` |
| serial evaluation | `irace --parallel` + outer `parallel` for tuning, explicit concurrency budget |
| parameters copy-pasted into 27 hard-coded lines | `predicted_params.csv` contract + validator |
| old logs/elites in the working tree | archived under `iraceCarlos/_archive/`; generated labels are git-ignored |
| Failed jobs could exit 0 | tuning/rescoring/evaluation propagate nonzero status and reject partial outputs |
| Cumulative route distance / unconditional validity marker | parser uses true per-route distance and rejects consistency-error text |
