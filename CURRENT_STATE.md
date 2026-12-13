# Current state of the MC-VRP thesis workspace

Survey date: 2026-12-13. Scope: `/home/cvega` (focus on `iraceCarlos/MC_irace`).

---

## 1. Top-level map

| Path | Size | What it is |
|---|---|---|
| `MCwGBv7.2_VRNS/` | 10 MB | C++ ILS/VNS solver for the Gradual Milk-Blending VRP (MCGB) + 74 `.mcgb` instances |
| `iraceCarlos/MC_irace/` | 41 MB | **Thesis workspace**: irace tuning, result extraction, ML-predicted-parameter evaluation |
| `iraceCarlos/` (root) | — | Unrelated older work: automatic tuning of a GA on **NK landscapes** (`ga-nk`, `inst/nk_*.inst`, `IRACE_nk_*.out`, `Respaldos_S0`, paths under `/home/elizabeth`, irace 3.3) |
| `R/` | 33 MB | Installed R library (`irace`, `Rcpp`, `data.table`, `R6`, `fs`, `withr`, `matrixStats`, `spacefillr`). No thesis code. |
| `.parallel/`, `.opencode/`, `snap/` | — | Tooling / runtime, not project data |

---

## 2. Files grouped by type

| Type | Count* | Role |
|---|---|---|
| `.log` | ~1013 | Almost all are irace run logs in `Respaldos_S*/` (1,000 of them) |
| `.txt` | ~643 | MCGB raw outputs (`predictedResultsFiles*`), extraction dumps (`input_files`), timing logs |
| `.mcgb` | 146 | Problem instances, **duplicated** in `MCwGBv7.2_VRNS/Instances/` and `MC_irace/Instances/` (74 each, byte-identical) |
| `.cpp` / `.h` | 15 / 14 | Solver source |
| `.o` | 15 | Build objects (ignored by git, should not be kept) |
| `MCGB` (no ext.) | 2 | Compiled solver, byte-identical copy in both folders |
| `.rsp`, `.Rdata` | ~85 | irace saved state snapshots (`Respaldos_S*/irace.Rdata_set*`) |
| `.R`, `.rdb`, `.rdx` | ~100 | Installed R packages under `R/` |
| `.sh` | 8 | Experiment harness (below) |
| `.py` | 9 | Result parsers/extractors |
| `.csv` | 10 | **Corrupt** re-validation output (`input_files/results_c*.csv`) |
| `.out` | 9 | Older experiment logs (superseded) |
| `.config` / `.tune` / `.conf` | 2 / 3 / 2 | irace parameter + training configuration |
| `.swp`, `.lock`, `.RData`, `.Rhistory` | 4 | Editor/runtime junk |

\* counts over `MCwGBv7.2_VRNS` + `iraceCarlos` only.

---

## 3. Solver components (`MCwGBv7.2_VRNS`)

The solver maximises `F.O. = INGRESO_LECHE − COSTO_TPTE` (milk revenue minus transport cost) subject to truck capacity, milk-type blending, quality/cell quotas.

| File(s) | Component | What it does |
|---|---|---|
| `Reader.*`, `ProblemInstance.*` | Input/model | Parses the CPLEX-like `.mcgb` format (nodes, farms, trucks, quotas, values, cell limits, distance matrix); builds distance/quality tables |
| `Node.*` (`Farm`, `Plant`), `Truck.*` | Entities | Farm (production, milk type, somatic cells), depot, truck capacity |
| `Route.*`, `Trip.*` | Solution pieces | Route = truck + ordered list of trips + type/`cType`; Trip = directed edge with production, cells, distance, benefit |
| `Solution.*` | State + objective | Holds routes, unvisited farms, recollected/unsatisfied demand; `isFeasible`, `updateSolution*`, `resetSolution`, `calculateBenefit`, `check`/`alwayscheck` |
| `Construction.*` | GRASP construction | Randomized greedy insertion using `RCL` (roulette over candidate trips), capacity/type feasibility |
| `ReorderNodes.*` | Operator 1 | Reorder/relocate visits inside a route (intra-route) |
| `DosOpt.*` | Operator 2 | 2-opt within a route |
| `OROpt.*` | Operator 3 | Or-opt: move a segment of 1–3 trips between two routes |
| `ExchangeNodes.*` | Operator 4 | Exchange segments between two routes |
| `Shift.*` | Helper | Computes the best insertion/shift of a segment; used by `OROpt` and `ExchangeNodes` (not dead code) |
| `Permutations.*` | Operator order | 24 hard-coded permutations; `IDSEQ` (0–23) selects the initial VNS operator order |
| `main.cpp` | ILS driver | Construct → sweep the 4 operators (first-improvement, restart sweep on improvement) → perturb best solution `PERT` times → repeat until `TMAX` or `TMAX/4` without improvement |

Parameters (also the irace search space): `RCL ∈ [0.2,1.0]`, `PERT ∈ [1,4]`, `IDSEQ ∈ [0,23]`, plus `TMAX` and instance.

### Solver state notes

- `main.cpp` is the **fixed** version (8 documented `FIX n` comments: IDSEQ shuffle, restart-after-improvement, `tBest` init, argc check, `Permutations` pointer, perturbation index range, `double` time, leaks/`std::shuffle`/RCL growth).
- The fixed binary is **already copied** to `MC_irace/MCGB` (md5 identical), so the thesis folder runs the fixed solver.
- The fix is **not committed**: in `MCwGBv7.2_VRNS` git shows `M main.cpp`, `M Makefile`, `M MCGB`, and the tracked `.main.cpp.swp` deleted. The only committed source is the defective version (`HEAD` = "PERT + IDSEQ new parameterms", 2024-12-23).
- `Solution.h` currently has `TyposRestringidos 0` and `Todos 0`, which **disables all milk-blending restrictions**. The README documents only the `1` settings. Confirm this is intentional before the new round.
- Minor dead-ish code: `Solution::getUnfilledRoutes` (declared, never called); several methods are flagged `//TODO ... revisar si sirve`.

---

## 4. Thesis workspace (`iraceCarlos/MC_irace`)

### 4.1 Intended pipeline

1. **Tune** – `ALL.sh` → `ToDoIRACE.sh` loops over `toTune/ALL.tune` (c1…c10) and calls irace (`tune-conf`, `ILS.config`) with `ILS.sh` as target runner; logs go to `Respaldos_S<seed>/IRACE_c<X>_<seed>.out*.log` (20 seeds × 10 instances × 5 restarts = ~1,000 logs).
2. **Extract** – `extractDataPerInstanceUtil.py` reads the elite configurations from those logs → `input_files/all_best_results_c<X>.txt`.
3. **Re-validate** – `run_parallel.sh` + `process_vrp.sh` re-run MCGB (60 s) on the tuned configs → `input_files/results_c<X>.csv` and `*_processed.txt`.
4. **Evaluate predictions** – `run_experiments.sh` runs MCGB on 9 instances with parameters supplied by three external models (`XGB`, `Feed Forward`, `Merge`) → `predictedResultsFiles2/`; `extract_data.py` builds a summary.

### 4.2 Component-by-component

| Item | Status | Notes |
|---|---|---|
| `ILS.sh` | keep | irace target runner; reads `$4` instance, `$6` RCL, `$8` PERT, `${10}` IDSEQ; returns `cost time` |
| `ILS.config` | keep | irace search space (RCL/PERT/IDSEQ) |
| `tune-conf` | keep (fragile) | single training instance file `inst/instanciac.inst` |
| `tune-conf_base` | keep | template without the instance line |
| `ToDoIRACE.sh` | **buggy** | `sed -i` mutates the *shared* `inst/instanciac.inst` in place; `ALL.sh` runs 20 copies in parallel ⇒ race on which instance irace reads. Also `mkdir` fails if folder exists, and the log name (`...out_5.log`) no longer matches the files on disk |
| `ALL.sh` | keep | 20 seeds in parallel |
| `toTune/ALL.tune` | keep | c1…c10 (the set actually used) |
| `ALL.tune` (root) | **stale** | lists c12…c21, not used by the current script |
| `Respaldos_S*/` (20 dirs, ~1,078 files) | keep as raw data | 5 restarts per instance/seed; extractor only needs the final elite section |
| `inst/instanciac.inst` | **state leakage** | currently contains `c10` left over from the last run |
| `extractDataOld.py` | **superseded** | older extractor (one file per seed, c1–c2 only) |
| `extractDataPerInstanceUtil.py` | current | takes top-3 elite of the *last* elite block in every `_N.log` variant |
| `targetValueUtil.py` | **unused** | standalone parser, not referenced by any script |
| `input_files/sample.py` | **unused** | ad-hoc parser, not referenced |
| `run_parallel.sh` | keep | drives `process_vrp.sh` over c1…c10 |
| `process_vrp.sh` | **broken output** | `cost`/`profit` capture *all* `F.O.` lines printed during the run, so fields contain newlines; CSVs are misaligned; `IsBestSolution` is always `TRUE` |
| `input_files/results_c*.csv` | **invalid** | consequence of the above (e.g. `results_c1.csv` is 1,018 lines for ~155 configs) |
| `input_files/*_processed.txt` | **invalid** | same multi-line parsing problem |
| `run_experiments.sh` | keep (re-run) | hard-coded predicted params for 9 instances × 3 models × 10 seeds; always invokes `./MCGB` |
| `predictedResultsFiles2/` | **valid but pre-fix** | clean campaign: 270 outputs (9×3×10), all with `F.O.` |
| `predictedResultsFiles/` | **contaminated** | earlier campaign; 40 files have no `F.O.` because `a62`/`a80` were used instead of `a62-DB`/`a80-DB`; mixed naming |
| `outstadingLog.out`, `outstadingLogFinal.out`, `outstadingLogFinal2.out` | **history** | three generations of the same run log |
| `mcgb_experiment_log.txt` | **mixed** | superset of both campaigns (487 run entries for 270 real runs) |
| `outputMCgb.out.log`, `output2MCGB.log`, `output3MCGB.out.log` | **history** | parsing/re-validation logs, one aborted by SIGHUP |
| `times.log`, `timesTanda1…5.log`, `nuevasTandas.log` | **history** | wall-clock logs of the tuning campaign, overlapping |
| `.RData`, `.Rhistory`, `.lock`, `.outstadingLogFinal2.out.swp`, empty `output_results/` | **junk** | safe to remove |
| `Instances/` | duplicate | byte-identical to `MCwGBv7.2_VRNS/Instances/` |

---

## 5. Findings that affect the new round

1. **Every experimental result predates the fix.** Raw outputs are from 2025-06-13…15; irace data from 2025-03…05. The fixed binary and `main.cpp` are from 2026-11-16. Nothing in `MC_irace` was produced with the fixed solver.
2. **The fix exists only as uncommitted working-tree changes.** Anything that rebuilds or checks out `HEAD` loses it. Commit/tag before touching the code again.
3. **Three tuning instances are parameter-saturated.** c2, c7 and c10 return exactly the same F.O. for any RCL/PERT/IDSEQ (reproduced today, e.g. c2 = 508.515 and c7 = 65.877 and c10 = 597.1 for both `RCL 0.22/3/23` and `RCL 0.90/1/4`). Consequently all 20 irace seeds "select" the same first configuration (RCL 0.223, PERT 3, IDSEQ 23) — an arbitrary tie, not a tuned result. Any ML label learned from c2/c7/c10 is noise.
4. **Tuning is unstable on c1…c9.** All 20 seeds yield 20 distinct winners. PERT is the only stable signal (c6: PERT=4 in 20/20; c5: 19/20; c4: 14/20; c3: 14/20 PERT=1; c8: 16/20 PERT=1); RCL and IDSEQ vary widely. A 2,000-evaluation budget per instance/seed does not converge to a reproducible configuration.
5. **Parallel tuning has a shared-file race.** `ALL.sh` launches 20 `ToDoIRACE.sh` jobs that all `sed -i` the same `inst/instanciac.inst`. irace may read a file rewritten by another seed, so some runs may not have tuned the instance named in their log.
6. **Re-validation CSVs are unusable** (`process_vrp.sh`), so the "cost/execution time/longest route" tables in `input_files/` should not be used for analysis.
7. **The prediction pipeline is not in this folder.** `XGB`, `Feed Forward` and `Merge` parameters are hard-coded; no training/prediction code or trained models are present. Since the labels came from the defective solver, the models will also need retraining (or at least re-validation).
8. **Blending restrictions are off** in `Solution.h` (`TyposRestringidos 0`, `Todos 0`). Decide and freeze this before generating comparable results.

## 6. Suggested preparation before the new experimental round

- [ ] Commit and tag the fixed solver (`main.cpp`, `Makefile`, fresh `MCGB`); remove `MCGB`/`.o` from git tracking and add them to `.gitignore`.
- [ ] Freeze/record `TyposRestringidos` and `Todos`; write the setting into the output header so runs are self-describing.
- [ ] Replace the shared `inst/instanciac.inst` mutation with a per-run (per-seed) instance file or a per-run `tune-conf` copy.
- [ ] Decide the tuning set: drop c2/c7/c10 (saturated) or tune on a combined/weighted set; keep a held-out instance group.
- [ ] Re-run tuning with the fixed binary; increase budget or reduce the search space (RCL/IDSEQ look noisy; PERT is informative).
- [ ] Fix extraction to use one canonical restart (latest elite) instead of all `_N.log` variants; delete `extractDataOld.py`, `targetValueUtil.py`, `sample.py` or fold them into one tool.
- [ ] Rewrite `process_vrp.sh` to take only the final `F.O.` (`tail -1`) and quote fields properly; regenerate the CSVs.
- [ ] Regenerate the predicted-parameter campaign with the fixed solver and retrain/rebuild the ML models.
- [ ] Archive `predictedResultsFiles/`, the `outstadingLog*` generations, `timesTanda*.log` and `output*MCGB*.log`; keep only `predictedResultsFiles2` (renamed with a version tag) and one consolidated log.
- [ ] Remove editor/temporary files (`.swp`, `.lock`, `.RData`, `.Rhistory`), the empty `output_results/`, and one of the two duplicated `Instances/` trees.
- [ ] Move or archive the unrelated NK-landscape work in `iraceCarlos/` (including the 14 MB `tempErr.out.log`).
- [ ] Make results reproducible: fixed seed list, version-stamped output directory, and a manifest of (instance, seed, method, params, binary hash).
