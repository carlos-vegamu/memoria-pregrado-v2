# State of the MC-VRP thesis workspace

_Last updated: 2026-12-17: campaign-readiness remediation applied; no experiment or data-generation campaign was started. Earlier notes are retained for historical context._

---

## 0. TL;DR

- The whole-run `IDSEQ` solver is **committed and tagged** at `c7388d9` (`v7.4-fixed`). Repository and deployed `MCGB` MD5 values both equal `464a02cea4c3ccd0b639024e747e0267`.
- `ILS.config` (`RCL`, `PERT`, `IDSEQ`) is the only search space. `ILS_reduced.config` was deleted because persistent `IDSEQ` makes its rationale obsolete.
- Seven stale pre-fix elite files were moved to `_archive/MC_irace_pre_fix_elites_2026-12-17/`; `input_files/` is empty and generated labels/results are git-ignored.
- Extraction now requires all 20 seeds × 13 instances, exactly one TANDA per race by default, normal irace completion, and negative post-fix objectives. It rejects missing, partial, mixed, or backwards campaigns before writing.
- Tuning, rescoring, and evaluation now propagate failures. Rescoring/evaluation reject invalid output, avoid promoting partial files, and refuse destructive overwrites.
- Route CSV parsing uses actual per-route distances from `Muestra Ruta Ordenada`, not the solver's cumulative `Ruta: totalDistance` values. No C++ file was edited for this remediation.
- `ILS.sh`, the CSV parser, and evaluation reject consistency-error text even though the solver still prints `Solution checked!` unconditionally.
- Prediction validation requires exactly the eight held-out instances × three models = 24 rows. Evaluation expects 240 files for ten seeds and requires `PREDICTIONS`; legacy parameters need explicit `ALLOW_LEGACY=1`.
- **Selected experimental protocol:** matched, uniform `TMAX=1800` CPU seconds for tuning, elite rescoring, and every evaluation instance/model, with `MAX_EVALS=300`. The former legacy 3600/7200/10800 evaluation budgets and 60-second tuning default are not part of this campaign.
- The notebooks in `notebooks/` are the ML source of truth. Their random-split validation, Merge integration, export, and baseline work remain pending. **No new tuning, extraction, rescoring, ML training, or evaluation campaign has been started.**

---

## 1. Layout after cleanup

| Path | Size | Contents |
|---|---|---|
| `MCwGBv7.2_VRNS/` | 11 MB | Solver source, 74 instances, fixed `MCGB` (git repo) |
| `iraceCarlos/MC_irace/` | ~8.4 MB | Thesis workspace: scripts, tuning data, clean pre-fix results |
| `iraceCarlos/_archive/` | ~17 MB | Recoverable archives (pre-fix logs, old campaigns, NK work) |
| `R/` | 33 MB | Installed R library (`irace`, `Rcpp`, …) |

`MC_irace` now contains:

```
ALL.sh  ILS.sh  ILS.config  ToDoIRACE.sh
process_vrp.sh  run_parallel.sh  run_experiments.sh
parse_mcgb_output.py  extractDataPerInstanceUtil.py  validate_predictions.py
tune-conf  tune-conf_base  toTune/ALL.tune
inst/instanciac_<13 tuning names>.inst # immutable per-instance files
input_files/                           # empty until a fresh, complete campaign
predictedResultsFiles2/                # clean pre-fix campaign (270 runs)
Instances/                             # 74 .mcgb instances
MCGB                                   # fixed binary (v7.3)
PIPELINE.md  CURRENT_STATE.md  .gitignore
```

Pre-fix tuning logs were moved to
`iraceCarlos/_archive/Respaldos_pre_fix/` (20 seed directories); new runs write
fresh `Respaldos_S<seed>/` directories here.

---

## 2. Solver (`MCwGBv7.2_VRNS`)

Component map (unchanged):

| Component | Role |
|---|---|
| `Reader`, `ProblemInstance` | Parse `.mcgb`; distance/quality/capacity tables |
| `Node` (`Farm`, `Plant`), `Truck` | Entities |
| `Route`, `Trip` | Route = truck + ordered trips; type/`cType`, capacity, distance, benefit |
| `Solution` | State, feasibility, objective `F.O. = INGRESO_LECHE − COSTO_TPTE`, consistency checks |
| `Construction` | GRASP construction with `RCL` |
| `ReorderNodes`, `DosOpt`, `OROpt`, `ExchangeNodes` | The four VNS operators |
| `Shift` | Insertion helper used by `OROpt` and `ExchangeNodes` |
| `Permutations` | 24 operator orders, selected by `IDSEQ` |
| `main.cpp` | ILS: build, operator sweeps, perturbation (`PERT`), time budget (`TMAX`, stagnation `TMAX/4`) |

### Build/test evidence (2026-12-13)

- `make clean && make` → success.
- Rebuilt binary differs from the previously deployed one by only 21 bytes (build metadata); behaviour is identical on control runs.
- `./MCGB` with no arguments → usage message, exit code 1 (fix FIX 4 verified).
- Test runs on the rebuilt binary: `c1 = 665.873`, `c2 = 508.515`, `c11 = 128.37`, all ending with `Solution checked!`.
- Repeated run with the same seed/args reproduced `665.873`.
- Committed as `fb0e48e` ("Fix ILS driver defects and rebuild MCGB"), tag `v7.3-fixed`.
- Whole-run `IDSEQ` persistence was subsequently committed as `c7388d9`, tag `v7.4-fixed`, with its already-built matching binary. An isolated rebuild on 2026-12-17 succeeded and reproduced the c1 smoke objective `659.947`.
- A full-space irace pilot on 2026-12-17 completed 200 evaluations with four workers and `MCGB_TMAX=10` in 290 seconds. Objectives were negative and elites were produced (`IDSEQ` 18, 21, 22).
- All 13 tuning and 8 evaluation instances passed one-second smoke runs on 2026-12-16.

---

## 3. What changed in this round

### 3.1 Harness fixes

| File | Change |
|---|---|
| `ToDoIRACE.sh` | Immutable per-instance inputs and per-race checkpoints; now aggregates irace failures and exits nonzero |
| `ALL.sh` | Explicit concurrency budget; propagates GNU Parallel/job failure |
| `ILS.sh` | Negates final profit; returns `NA` on solver failure, missing completion, or consistency-error text |
| `process_vrp.sh` | Full-layout elite parsing; rejects any failed run and atomically promotes complete run/route CSVs |
| `parse_mcgb_output.py` | Validates output before writing; supports `--check-only`; detects consistency errors and parses true per-route distance |
| `run_parallel.sh` | Parallel rescoring with overridable resources and nonzero failure propagation |
| `run_experiments.sh` | Requires validated predictions; validates each output, refuses overwrites, counts valid runs, and exits nonzero on any failure |
| `extractDataPerInstanceUtil.py` | Requires complete post-fix logs for all expected races, rejects mixed TANDA/positive objectives, validates before writing |
| `validate_predictions.py` | Requires exactly 24 rows for the eight held-out instances and three models, with finite in-range values |
| `ILS_reduced.config` | Deleted; persistent `IDSEQ` is tuned through `ILS.config` |
| `PIPELINE.md` | New end-to-end runbook |

Verified: objective negation, full-space pilot, isolated solver rebuild, all-instance smoke runs, parser route distances, prediction-table rejection cases, and failure propagation. Tests use temporary directories only; no campaign data was generated.

### 3.2 Removed / archived

Archive: `iraceCarlos/_archive/mc_irace_prefix_data.tar.gz` (~432 KB) and `.../nk-landscape-work.tar.gz` (~2.6 MB).

| Removed | Reason |
|---|---|
| `predictedResultsFiles/` | Contaminated campaign: 40 files without `F.O.` (`a62`/`a80` instead of `a62-DB`/`a80-DB`); the other 230 are valid but pre-fix and use a disjoint seed set |
| `outstadingLog.out`, `outstadingLogFinal.out`, `outstadingLogFinal2.out` | Three generations of the same log |
| `mcgb_experiment_log.txt` | Full log mixing both campaigns (487 entries for 270 runs) |
| `outputMCgb.out.log`, `output2MCGB.log`, `output3MCGB.out.log` | Re-validation logs, one aborted |
| `times.log`, `timesTanda1..5.log`, `nuevasTandas.log` | Overlapping wall-clock logs |
| `extractDataOld.py`, `targetValueUtil.py`, `input_files/sample.py` | Superseded/unreferenced |
| `input_files/results_c*.csv`, `input_files/*_processed.txt` | Invalid multi-line parsing |
| root `ALL.tune` (c12–c21) | Stale tuning set |
| `.RData`, `.Rhistory`, `.lock`, `.swp`, `output_results/`, `inst/newOutput.log` | Junk |
| `all_results_summary.txt`, `processed_results.txt`, `irace.Rdata` | Header-only / obsolete state |
| `iraceCarlos/` NK-landscape work (`ga-nk*`, `inst/nk_*`, `IRACE_nk_*`, `Respaldos_S0`, `tempErr.out.log`, …) | Unrelated to the thesis |
| `Respaldos_S*/` (20 seed dirs) | Moved to `iraceCarlos/_archive/Respaldos_pre_fix/`; pre-fix tuning data |
| `input_files/all_best_results_{c1,c3,c4,c5,c6,c8,c9}.txt` | Quarantined in `_archive/MC_irace_pre_fix_elites_2026-12-17/`; positive means and five mixed TANDA variants |
| `ILS_reduced.config` | Deleted; its first-sweep-only `IDSEQ` rationale no longer applies |

**`predictedResultsFiles/` deletion is safe**: the clean campaign (`predictedResultsFiles2/`, 270/270 runs with `F.O.`) covers the same 9 instances × 3 methods × 10 seeds. The archived copy keeps the 230 pre-fix runs in case they are needed for a "before" comparison.

### 3.3 Git

- `MCwGBv7.2_VRNS`: `c7388d9`, tag `v7.4-fixed` (persistent-IDSEQ source + matching binary). The earlier `fb0e48e`/`v7.3-fixed` tag is retained.
- `MC_irace`: readiness remediation is present in the working tree; generated elites and result CSVs are ignored. The three staged notebook renames predate this remediation and were preserved.
- `MCGB` is ignored in `MC_irace`; the canonical binary lives in the solver repo and both MD5 values are `464a02cea4c3ccd0b639024e747e0267`.

---

## 4. Stability: root causes and plan

### 4.1 Why the old tuning was unstable

1. **`IDSEQ` was almost irrelevant before `v7.4-fixed` (historical).** The old driver shuffled operator order after the first sweep. The current solver keeps the selected order for the whole run, so `IDSEQ` is now included in `ILS.config`; the reduced configuration was removed.
2. **Budget mismatch.** `ILS.sh` tuned at `TMAX = 60 s`, while evaluation used `3600/7200/10800 s`. With the `TMAX/4` stagnation rule, a tuning run effectively stops after ~15 s without improvement. Parameters selected on a 60 s budget are not necessarily best at 1 h.
3. **Saturated instances.** c2, c7, c10 return identical `F.O.` for any parameters; their races cannot discriminate and the winner is just the first sampled config. Evidence in §4.1.1.
4. **Small budget vs. search space.** 2,000 experiments per (instance, seed) over `RCL × PERT × IDSEQ` is not enough; 20 seeds produced 20 distinct winners on most instances.
5. **Time-based stopping is machine-dependent.** `clock()` makes results sensitive to CPU load/speed; comparisons across machines are not reproducible.
6. **Two RNG sources.** `srand/rand` for the algorithm and `std::mt19937` for shuffling; a single seeded generator would be cleaner.
7. **Target-runner sign.** irace minimizes the value returned by the target runner, but MCGB's `F.O.` is profit (`INGRESO_LECHE − COSTO_TPTE`), where higher is better. `ILS.sh` now returns `-F.O.` so the race maximizes profit. Before reusing any pre-fix tuning labels, verify that the old target runner negated the objective too; if it returned positive `F.O.`, those elites were selected backwards.

### 4.1.1 Evidence for saturation (2026-12-13)

Grid: 8 parameter sets (RCL ∈ {0.20, 0.35, 0.50, 0.65, 0.80, 1.00}, PERT ∈ {1,2,3,4}, IDSEQ ∈ {0,3,7,9,12,17,23}) × 3 seeds (11, 22, 33) = 24 runs per instance, `TMAX = 25 s`, same binary.

| Instance | Runs | Distinct F.O. | Min | Max | SD |
|---|---:|---:|---:|---:|---:|
| c1 (control) | 24 | **16** | 663.174 | 674.541 | 2.7072 |
| c2 | 24 | **1** | 508.515 | 508.515 | 0 |
| c7 | 24 | **1** | 65.877 | 65.877 | 0 |
| c10 | 24 | **1** | 597.100 | 597.100 | 0 |

For c2/c7/c10 the milk revenue, number of routes and total collected milk are also constant across all 24 runs. A longer budget (`TMAX = 180 s`, two extreme configurations) reproduces exactly the same values (c2 508.515, c7 65.877, c10 597.100), so this is not a "needs more time" effect.

**Mechanism (corrected 2026-12-17).** `COSTO_TPTE` is the **sum of trip distances across all routes** (`Solution::getTotalBenefit`), not the longest-route distance. `F.O. = INGRESO_LECHE − COSTO_TPTE`. The observed objective remains flat on these instances even though route assignments differ, but the earlier longest-route explanation was incorrect. The `Ruta: totalDistance` print is cumulative across routes; the CSV parser now uses each `Muestra Ruta Ordenada` distance instead. Instance shape:

| Instance | Farms | Trucks | Capacity | Demand | Cap/demand | Farm types (A/B/C) |
|---|---:|---:|---:|---:|---:|---|
| c1 | 30 | 3 | 90000 | 80749 | 1.11 | 15/13/2 |
| c2 | 20 | 3 | 90000 | 83501 | 1.08 | 14/6/0 |
| c7 | 28 | 1 | 30000 | 20274 | 1.48 | 10/16/2 |
| c10 | 10 | 2 | 60000 | 50340 | 1.19 | 7/2/1 |

c7 is a single-truck TSP with large slack, c10 has only 10 farms, and c2 has no type-C farms and is 89% type A. c1 is the largest and most heterogeneous. This explains why c1 is sensitive and the other three are not. (The pre-fix evaluation also showed zero variance for c11, c13, c16, c18 and c22, which may share the same effect; worth checking before the new campaign.)

### 4.2 Recommended settings

- **Search space resolved:** use `ILS.config` with `RCL`, `PERT`, and whole-run `IDSEQ`; no reduced variant remains.
- **Budget protocol resolved:** matched, uniform `TMAX=1800` CPU seconds for candidate generation, elite labels, and final evaluation; `MAX_EVALS=300`. This favors selection fidelity over runtime and replaces the legacy per-instance evaluation budgets.
- **Saturated training instances resolved:** c2/c7/c10 are excluded; evaluation instances remain held out as documented in `PIPELINE.md`.
- Use `irace --parallel` with an explicit concurrency budget; keep `deterministic = FALSE`.
- Keep a fixed seed list and the same seed across configurations (irace already pairs seeds per instance repetition).
- Optionally add an iteration-based stopping criterion to MCGB so results do not depend on wall/CPU speed.

### 4.3 Note on the "shared instance file" issue

My earlier concern is now **withdrawn as a likely cause**. A probe run confirmed irace calls the target runner as `configID instanceID seed instanceName params...`; `ILS.sh` uses the right positions, and `sed -i` uses atomic rename, so readers never see a partial file. No evidence of mislabelled runs was found. The probability of a collision was low; nevertheless the new design (one immutable file per instance + one config file per run) eliminates the class of problem entirely.

### 4.4 Parallel execution

`ToDoIRACE.sh` now forwards `IRACE_PARALLEL` to `irace --parallel`; `ALL.sh` exports it and prints the total concurrency (`NCORES × IRACE_PARALLEL`). Keep it ≤ `nproc` (32 here). Parallel scheduling changes experiment order, so a campaign is reproducible for a fixed `(seed, IRACE_PARALLEL)` but not across different parallel settings — record it.

Pilot validated on c1 with the full space: `MAX_EVALS=200`, `--parallel 4`, `MCGB_TMAX=10` → 200 evaluations in 290 s, negative objectives, and valid elites. Full commands are in `PIPELINE.md`.

---

## 5. Milk-blending restrictions — resolved: `0/0`

Confirmed: **`0/0` (unrestricted blending) is the model of record.** No code change is needed; the current `Solution.h` is correct.

### 5.1 Flag semantics (for reference)

Types are stored as `0 = A`, `1 = B`, `2 = C`.

| Flags | Behaviour |
|---|---|
| `TyposRestringidos 0` | **No restriction**: any route may mix A, B and C freely. `cType` is never set/enforced. **Current / intended.** |
| `TyposRestringidos 1`, `Todos 1` | Strict segregation: every farm in a route must have the same type. |
| `TyposRestringidos 1`, `Todos 0` | Only A+C forbidden; A+B and B+C allowed (the variant described in the solver `README`). |

Enforcement points (inactive under `0/0`): `Solution::isFeasible`, `updateSolution`/`updateSolution2`/`stepUpdateSolution`, `updateCriticalType`, `Solution::check`, and the critical-type recomputation in `ExchangeNodes`/`OROpt`.

### 5.2 Consequence

- All current and future results solve the **unrestricted-blending** problem. Do not change the flags mid-campaign.
- If a comparison is ever wanted, keep `0/0` as the baseline and treat `1/0` / `1/1` as separate experiments (they require a recompile).
- The solver `README` still describes the restricted variants. Note in the thesis (or update the README) that `0/0` is the intended model, to avoid future confusion.

---

## 6. Remaining risks / next steps

- [x] Target-runner sign fixed: `ILS.sh` returns `-F.O.` so irace maximizes profit.
- [x] Blending variant resolved: `0/0` is the model of record.
- [x] Pre-fix tuning logs moved to `iraceCarlos/_archive/Respaldos_pre_fix/`.
- [x] `IDSEQ` persists for the whole run, is committed/tagged, and remains in `ILS.config`.
- [x] c2/c7/c10 removed from training; thirteen-instance training and eight-instance held-out sets are synchronized.
- [x] Stale elite files quarantined and strict extraction/failure/validity/prediction checks added.
- [x] Protocol recorded: matched uniform `TMAX=1800`, `MAX_EVALS=300`; script defaults and runbook are synchronized.
- [ ] When authorized, run fresh tuning with `v7.4-fixed`, `MCGB_TMAX=1800`, `MAX_EVALS=300`, keeping `NCORES × IRACE_PARALLEL ≤ nproc`.
- [ ] Improve the source-of-truth notebooks in a later ML session using `ML_FOLLOWUP_PROMPT.md`: grouped validation, leakage checks, repeated-run aggregation, Merge integration, non-ML baseline, and `predicted_params.csv` export.
- [ ] Only after post-fix labels and validated predictions exist, run evaluation in a fresh directory and require 240 valid outputs for ten seeds.
- [ ] Version-stamp every campaign (binary hash, flags, search space, `TMAX`, `IRACE_PARALLEL`, seed list, commit).
- [ ] Optional solver hygiene: single seeded `mt19937`; remove unused/TODO methods (`getUnfilledRoutes`, `routeVisitsAtLeastOneFarm/MoreThanOneFarm`); make stopping criterion machine-independent.

---

## 7. Retained pre-fix findings (for the thesis narrative)

- All pre-fix data: irace logs 2025-03…05, evaluation outputs 2025-06-13…15; the fixed solver is 2026-11-16.
- c2/c7/c10 are parameter-saturated: 24-run grid → 1 distinct `F.O.` each, versus 16 for c1 (SD 2.71); reproduced at `TMAX=180 s`. The saturation observation is retained, but its former longest-route explanation was corrected: `COSTO_TPTE` sums trip distance over all routes.
- On c1…c9, 20 irace seeds produced 20 distinct winners; only `PERT` was stable per instance (c6: 4 in 20/20; c5: 19/20; c4: 14/20; c3: 14/20 = 1; c8: 16/20 = 1).
- `predictedResultsFiles/` contained 40 runs with no `F.O.` due to the `a62`/`a80` filename error; the clean rerun is `predictedResultsFiles2/`.
- irace `--parallel` pilot (c1, 200 evaluations, 4 workers, `TMAX=10`): 285 s, no `NA`s, valid elites.
- Pre-fix irace logs show **positive** mean values. irace minimises the target-runner value, so the old harness was minimising profit instead of maximising it. Those elite selections are backwards; do not reuse them. The fixed `ILS.sh` returns `-F.O.`.
