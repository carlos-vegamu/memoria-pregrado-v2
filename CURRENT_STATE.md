# State of the MC-VRP thesis workspace

_Last updated: 2026-12-13, after cleanup round 1._

---

## 0. TL;DR

- The fixed solver is **committed and tagged** (`fb0e48e`, tag `v7.3-fixed`), rebuilt from source, and the rebuilt binary is deployed to `MC_irace/MCGB`.
- The pre-fix mess is **archived and removed** (logs, contaminated campaign, stale extractors, broken CSVs). The working tree dropped from 1,937 to 1,586 files (~51 MB → ~36 MB); everything removed is recoverable from `iraceCarlos/_archive/`.
- The experiment harness was **repaired**: per-instance tuning files (no shared mutable state), correct final-`F.O.` parsing, clean CSV output, versioned output directory for new runs.
- **Three decisions block the new campaign:** (1) which milk-blending restriction variant is the model of record, (2) drop `IDSEQ` from tuning and re-tune, (3) regenerate the ML predictions/models, because all labels came from the defective solver.
- All pre-fix results (tuning and evaluation) are obsolete but preserved for reference.

---

## 1. Layout after cleanup

| Path | Size | Contents |
|---|---|---|
| `MCwGBv7.2_VRNS/` | 11 MB | Solver source, 74 instances, fixed `MCGB` (git repo) |
| `iraceCarlos/MC_irace/` | ~22 MB | Thesis workspace: scripts, tuning data, clean pre-fix results |
| `iraceCarlos/_archive/` | 3 MB | Recoverable archives of everything removed this round |
| `R/` | 33 MB | Installed R library (`irace`, `Rcpp`, …) |

`MC_irace` now contains:

```
ALL.sh  ILS.sh  ILS.config  ILS_reduced.config  ToDoIRACE.sh
process_vrp.sh  run_parallel.sh  run_experiments.sh
parse_mcgb_output.py  extractDataPerInstanceUtil.py
tune-conf  tune-conf_base  toTune/ALL.tune
inst/instanciac_c1..c10.inst          # immutable per-instance files
input_files/all_best_results_c1..c10.txt
predictedResultsFiles2/               # clean pre-fix campaign (270 runs)
Respaldos_S*/                          # pre-fix irace logs (20 seeds)
Instances/                             # 74 .mcgb instances
MCGB                                   # fixed binary (v7.3)
CURRENT_STATE.md  .gitignore
```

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

---

## 3. What changed in this round

### 3.1 Harness fixes

| File | Change |
|---|---|
| `ToDoIRACE.sh` | One immutable `inst/instanciac_<set>.inst` per instance; a per-run `tune-conf_<set>`; `mkdir -p`; per-seed timing log; no `sed` mutation |
| `ILS.sh` | Correct arg positions kept; final `F.O.` only (`tail -1`); `TMAX` from `MCGB_TMAX`; safe temp files; `NA` on failure |
| `process_vrp.sh` | Rewritten: one row per `(seed, config)`, no multi-line fields, output next to input |
| `parse_mcgb_output.py` | New robust parser: final scalars, route table, milk type/truck (the old parser usually emitted `N/A`) |
| `run_parallel.sh` | Uses the new parser/outputs; `NCORES`/`TMAX` overridable |
| `run_experiments.sh` | Outputs to `predictedResultsFiles_v73/` by default so the archived campaign is never mixed in |
| `extractDataPerInstanceUtil.py` | Writes directly to `input_files/` |
| `ILS_reduced.config` | New RCL+PERT-only search space for stable tuning |

Verified: `ILS.sh` returned `665.873 7.744820`; a dry-run of `ToDoIRACE.sh` generated correct per-run configs; `process_vrp.sh` produced clean `results_c1.csv` and `routes_c1.csv` with correct milk types/trucks.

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

**`predictedResultsFiles/` deletion is safe**: the clean campaign (`predictedResultsFiles2/`, 270/270 runs with `F.O.`) covers the same 9 instances × 3 methods × 10 seeds. The archived copy keeps the 230 pre-fix runs in case they are needed for a "before" comparison.

### 3.3 Git

- `MCwGBv7.2_VRNS`: `fb0e48e`, tag `v7.3-fixed` (source + rebuilt binary).
- `MC_irace`: `45238f1` (harness fixes, cleanup, tracked `input_files/all_best_results_*.txt`, `.gitignore` for logs/data).
- `MCGB` is ignored in `MC_irace`; the canonical binary lives in the solver repo.

---

## 4. Stability: root causes and plan

### 4.1 Why the old tuning was unstable

1. **`IDSEQ` is almost irrelevant.** `main.cpp` shuffles the operator order at every iteration `j > 1`, so `IDSEQ` only fixes the **first** sweep. Over a 60 s or 3600 s run it has no measurable effect. Tuning 24 values of it injects pure noise into the race.
2. **Budget mismatch.** `ILS.sh` tuned at `TMAX = 60 s`, while evaluation used `3600/7200/10800 s`. With the `TMAX/4` stagnation rule, a tuning run effectively stops after ~15 s without improvement. Parameters selected on a 60 s budget are not necessarily best at 1 h.
3. **Saturated instances.** c2, c7, c10 return identical `F.O.` for any parameters (verified), so their races cannot discriminate; the winner is just the first sampled config.
4. **Small budget vs. search space.** 2,000 experiments per (instance, seed) over `RCL × PERT × IDSEQ` is not enough; 20 seeds produced 20 distinct winners on most instances.
5. **Time-based stopping is machine-dependent.** `clock()` makes results sensitive to CPU load/speed; comparisons across machines are not reproducible.
6. **Two RNG sources.** `srand/rand` for the algorithm and `std::mt19937` for shuffling; a single seeded generator would be cleaner.

### 4.2 Recommended settings

- Use `ILS_reduced.config` (`RCL`, `PERT` only) and fix `IDSEQ = 0`. This cuts the space by 24×.
- Tune at the same `TMAX` used for evaluation. If that is too expensive, use a **two-stage** protocol: tune at 60 s, then re-evaluate the top 5–10 elites at the real budget and select on that.
- Exclude c2/c7/c10 from tuning (use them only as sanity checks), or replace them with harder instances.
- Raise `--max-experiments` and/or use irace `--parallel`; keep `deterministic = FALSE`.
- Keep a fixed seed list and the same seed across configurations (irace already pairs seeds per instance repetition).
- Optionally add an iteration-based stopping criterion to MCGB so results do not depend on wall/CPU speed.

### 4.3 Note on the "shared instance file" issue

My earlier concern is now **withdrawn as a likely cause**. A probe run confirmed irace calls the target runner as `configID instanceID seed instanceName params...`; `ILS.sh` uses the right positions, and `sed -i` uses atomic rename, so readers never see a partial file. No evidence of mislabelled runs was found. The probability of a collision was low; nevertheless the new design (one immutable file per instance + one config file per run) eliminates the class of problem entirely.

---

## 5. Open question for the advisor: milk-blending restrictions

### 5.1 What the flags do

Types are stored as `0 = A`, `1 = B`, `2 = C`. `Solution.h` currently has:

```cpp
#define TyposRestringidos 0
#define Todos 0
```

| Flags | Behaviour |
|---|---|
| `TyposRestringidos 0` | **No restriction**: any route may mix A, B and C freely. `cType` is never set/enforced. |
| `TyposRestringidos 1`, `Todos 1` | **Strict segregation**: every farm in a route must have the same type. |
| `TyposRestringidos 1`, `Todos 0` | **Only A+C forbidden**; A+B and B+C allowed. This is the variant described in `README`. |

Enforcement points: `Solution::isFeasible`, `updateSolution`/`updateSolution2`/`stepUpdateSolution`, `updateCriticalType`, `Solution::check`, and the critical-type recomputation in `ExchangeNodes`/`OROpt`.

### 5.2 Impact

- With the current `0/0` setting the solver is solving a **relaxation** of the version described in the README. Routes may combine A and C, so the feasible region is larger and `F.O.` can be higher; the structure and number of routes change.
- Results obtained with `0/0` are **not comparable** to results with `1/0` or `1/1`. The tuning results (`RCL`, `PERT`) may also differ because the neighbourhood feasibility changes.
- If the thesis definition forbids A+C, the pre-fix and any new `0/0` results do not answer the stated problem.
- There is a minor inconsistency: `updateCriticalType` reads `Todos` without checking `TyposRestringidos`. Avoid mixed settings such as `0/1`.
- Because the flags are compile-time `#define`s, comparing variants requires recompiling; a runtime flag would be preferable for the experiments.

### 5.3 What to ask the advisor

1. Which variant is the **model of record**: unrestricted blending, A+C forbidden, or full segregation?
2. Should the thesis report one variant or a comparison of the three?
3. If restrictions are part of the model, should the flags become runtime parameters (recommended) so both variants can be run without recompiling?

Until this is settled, do not start the new tuning campaign.

---

## 6. Remaining risks / next steps

- [ ] Confirm the blending variant and set the flags (advisor).
- [ ] Re-run tuning with the fixed binary, `ILS_reduced.config`, and a corrected budget/instance set.
- [ ] Regenerate the ML predictions and retrain the XGB / Feed Forward / Merge models on post-fix labels; the current parameters are hard-coded and pre-fix.
- [ ] Update `run_experiments.sh` parameters after the models are retrained.
- [ ] Consider version-stamping every output (binary hash, flags, commit) and keeping a manifest per campaign.
- [ ] Decide whether the pre-fix `Respaldos_S*/` and `predictedResultsFiles2/` should be kept long-term or archived once the new data exists.
- [ ] Optional solver hygiene: single seeded `mt19937`; remove unused/TODO methods (`getUnfilledRoutes`, `routeVisitsAtLeastOneFarm/MoreThanOneFarm`); make stopping criterion machine-independent.

---

## 7. Retained pre-fix findings (for the thesis narrative)

- All pre-fix data: irace logs 2025-03…05, evaluation outputs 2025-06-13…15; the fixed solver is 2026-11-16.
- c2/c7/c10 are parameter-saturated; their tuned winners are arbitrary ties.
- On c1…c9, 20 irace seeds produced 20 distinct winners; only `PERT` was stable per instance (c6: 4 in 20/20; c5: 19/20; c4: 14/20; c3: 14/20 = 1; c8: 16/20 = 1).
- `predictedResultsFiles/` contained 40 runs with no `F.O.` due to the `a62`/`a80` filename error; the clean rerun is `predictedResultsFiles2/`.
