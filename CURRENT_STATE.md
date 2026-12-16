# State of the MC-VRP thesis workspace

_Last updated: 2026-12-16: fixed binary redeployed after making IDSEQ order persist for the whole run; saturated training instances c2/c7/c10 replaced by c15/c50-DB/c75-DB. Earlier notes are from cleanup round 1 (2026-12-13)._

---

## 0. TL;DR

- The fixed solver is **committed and tagged** (`fb0e48e`, tag `v7.3-fixed`), rebuilt from source, and the rebuilt binary is deployed to `MC_irace/MCGB`.
- The pre-fix mess is **archived and removed** (logs, contaminated campaign, stale extractors, broken CSVs). The working tree dropped from 1,937 to 1,586 files (~51 MB → ~36 MB); everything removed is recoverable from `iraceCarlos/_archive/`.
- The experiment harness was **repaired**: per-instance tuning files (no shared mutable state), correct final-`F.O.` parsing, clean CSV output, versioned output directory for new runs.
- **Blending model resolved:** `0/0` (unrestricted blending) is the model of record; no code change.
- **Two tuning decisions remain** (advisor): keep or drop `IDSEQ`, and keep or drop the saturated instances c2/c7/c10. **The ML predictions/models must be regenerated**, because all labels came from the defective solver.
- **Parallel tuning is wired in and validated** (`irace --parallel` + outer `parallel`), and the pre-fix tuning logs were archived.
- All pre-fix results are obsolete for the new campaign but preserved for reference.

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
ALL.sh  ILS.sh  ILS.config  ILS_reduced.config  ToDoIRACE.sh
process_vrp.sh  run_parallel.sh  run_experiments.sh
parse_mcgb_output.py  extractDataPerInstanceUtil.py  validate_predictions.py
tune-conf  tune-conf_base  toTune/ALL.tune
inst/instanciac_c1..c10.inst          # immutable per-instance files
input_files/all_best_results_c1..c10.txt
predictedResultsFiles2/               # clean pre-fix campaign (270 runs)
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

---

## 3. What changed in this round

### 3.1 Harness fixes

| File | Change |
|---|---|
| `ToDoIRACE.sh` | One immutable `inst/instanciac_<set>.inst` per instance; a per-run `tune-conf_<set>`; `mkdir -p`; per-seed timing log; no `sed` mutation; forwards `IRACE_PARALLEL` to `--parallel` |
| `ALL.sh` | Exposes `NCORES`/`IRACE_PARALLEL`, prints total concurrency |
| `ILS.sh` | Correct arg positions kept; final `F.O.` only (`tail -1`); returns `-F.O.` because irace minimizes; `TMAX` from `MCGB_TMAX`; safe temp files; `NA` on failure |
| `process_vrp.sh` | Rewritten: one row per `(seed, config)`, no multi-line fields, output next to input |
| `parse_mcgb_output.py` | New robust parser: final scalars, route table, milk type/truck (the old parser usually emitted `N/A`) |
| `run_parallel.sh` | Uses the new parser/outputs; `NCORES`/`TMAX` overridable |
| `run_experiments.sh` | Outputs to `predictedResultsFiles_v73/` by default; consumes `predicted_params.csv` via `PREDICTIONS=` (legacy hard-coded table remains as fallback) |
| `extractDataPerInstanceUtil.py` | Writes directly to `input_files/`; `RESPALDOS_ROOT` selects the log root; handles reduced elites; `TOP_N` selects how many per log |
| `ILS_reduced.config` | New RCL+PERT-only search space for stable tuning |
| `PIPELINE.md` | New end-to-end runbook |

Verified: `ILS.sh` returned `-665.873 7.744820` (negated profit for irace); a dry-run of `ToDoIRACE.sh` generated correct per-run configs; `process_vrp.sh` produced clean `results_c1.csv` and `routes_c1.csv` with correct milk types/trucks.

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

**Mechanism.** `COSTO_TPTE` is the **longest route distance** (e.g. c2 always 744), not the sum of route distances. `F.O. = INGRESO_LECHE − COSTO_TPTE`. In these instances every configuration reaches the same longest-route bound, so the objective is flat even though the route assignments differ. Instance shape supports this:

| Instance | Farms | Trucks | Capacity | Demand | Cap/demand | Farm types (A/B/C) |
|---|---:|---:|---:|---:|---:|---|
| c1 | 30 | 3 | 90000 | 80749 | 1.11 | 15/13/2 |
| c2 | 20 | 3 | 90000 | 83501 | 1.08 | 14/6/0 |
| c7 | 28 | 1 | 30000 | 20274 | 1.48 | 10/16/2 |
| c10 | 10 | 2 | 60000 | 50340 | 1.19 | 7/2/1 |

c7 is a single-truck TSP with large slack, c10 has only 10 farms, and c2 has no type-C farms and is 89% type A. c1 is the largest and most heterogeneous. This explains why c1 is sensitive and the other three are not. (The pre-fix evaluation also showed zero variance for c11, c13, c16, c18 and c22, which may share the same effect; worth checking before the new campaign.)

### 4.2 Recommended settings

- **`IDSEQ` decision postponed** until the advisor discussion. Two options: (a) keep `ILS.config` and tune it, or (b) use `ILS_reduced.config` (RCL+PERT, `IDSEQ` fixed to 0). Option (b) cuts the space 24× and removes noise, but changes the experimental design. If the decision is to keep `IDSEQ`, consider changing `main.cpp` so the chosen order constrains **all** sweeps, not just the first; that is an algorithm change and needs separate validation.
- **Match budgets:** tune with the same `MCGB_TMAX` used at evaluation. If 3600 s per evaluation is too expensive, use the two-stage protocol (short tuning, re-select top elites at the real budget) and report it.
- **Saturated instances:** decision postponed. Until then, c2/c7/c10 produce arbitrary ties; do not use them as tuning labels.
- Use `irace --parallel` with an explicit concurrency budget; keep `deterministic = FALSE`.
- Keep a fixed seed list and the same seed across configurations (irace already pairs seeds per instance repetition).
- Optionally add an iteration-based stopping criterion to MCGB so results do not depend on wall/CPU speed.

### 4.3 Note on the "shared instance file" issue

My earlier concern is now **withdrawn as a likely cause**. A probe run confirmed irace calls the target runner as `configID instanceID seed instanceName params...`; `ILS.sh` uses the right positions, and `sed -i` uses atomic rename, so readers never see a partial file. No evidence of mislabelled runs was found. The probability of a collision was low; nevertheless the new design (one immutable file per instance + one config file per run) eliminates the class of problem entirely.

### 4.4 Parallel execution

`ToDoIRACE.sh` now forwards `IRACE_PARALLEL` to `irace --parallel`; `ALL.sh` exports it and prints the total concurrency (`NCORES × IRACE_PARALLEL`). Keep it ≤ `nproc` (32 here). Parallel scheduling changes experiment order, so a campaign is reproducible for a fixed `(seed, IRACE_PARALLEL)` but not across different parallel settings — record it.

Pilot validated on c1: `MAX_EVALS=200`, `--parallel 4`, `MCGB_TMAX=10` → 200 evaluations in 285 s, elite configs produced, no `NA`s. Full commands are in `PIPELINE.md`.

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
- [ ] Decide whether `IDSEQ` stays in the search space or the operator order is made to constrain all sweeps (`main.cpp` change), then re-tune.
- [ ] Decide with the advisor whether c2/c7/c10 (and possibly c11/c13/c16/c18/c22) stay in the tuning set. **Update 2026-12-16:** c2/c7/c10 were removed from training; `toTune/ALL.tune` and the extractor now use `c1,c3,c4,c5,c6,c8,c9,c12,c15,c50-DB,c75-DB,a55-DB,a61-DB`. `c12`, `a55-DB` and `a61-DB` were added for sensitivity and size coverage; `c12` was moved out of the held-out evaluation set, which is now `c11,c13,c14,c16,c18,c22,a62-DB,a80-DB`.
- [ ] Align tuning and evaluation budgets (`MCGB_TMAX`); choose matched-budget or two-stage.
- [ ] Re-run tuning with the fixed binary and `irace --parallel`, keeping `NCORES × IRACE_PARALLEL ≤ nproc`.
- [ ] Regenerate the ML predictions and retrain the XGB / Feed Forward / Merge models on post-fix labels; the current parameters are hard-coded and pre-fix.
- [ ] Update `run_experiments.sh` parameters after the models are retrained.
- [ ] Version-stamp every campaign (binary hash, flags, search space, `TMAX`, `IRACE_PARALLEL`, seed list, commit).
- [ ] Optional solver hygiene: single seeded `mt19937`; remove unused/TODO methods (`getUnfilledRoutes`, `routeVisitsAtLeastOneFarm/MoreThanOneFarm`); make stopping criterion machine-independent.

---

## 7. Retained pre-fix findings (for the thesis narrative)

- All pre-fix data: irace logs 2025-03…05, evaluation outputs 2025-06-13…15; the fixed solver is 2026-11-16.
- c2/c7/c10 are parameter-saturated: 24-run grid → 1 distinct `F.O.` each, versus 16 for c1 (SD 2.71); reproduced at `TMAX=180 s`. `COSTO_TPTE` is the longest route, and every configuration reaches the same bound.
- On c1…c9, 20 irace seeds produced 20 distinct winners; only `PERT` was stable per instance (c6: 4 in 20/20; c5: 19/20; c4: 14/20; c3: 14/20 = 1; c8: 16/20 = 1).
- `predictedResultsFiles/` contained 40 runs with no `F.O.` due to the `a62`/`a80` filename error; the clean rerun is `predictedResultsFiles2/`.
- irace `--parallel` pilot (c1, 200 evaluations, 4 workers, `TMAX=10`): 285 s, no `NA`s, valid elites.
- Pre-fix irace logs show **positive** mean values. irace minimises the target-runner value, so the old harness was minimising profit instead of maximising it. Those elite selections are backwards; do not reuse them. The fixed `ILS.sh` returns `-F.O.`.
