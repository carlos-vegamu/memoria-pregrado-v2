# Prompt for the later ML-remediation session

Copy the text below into the later session:

---

Review and improve the ML phase in `/home/cvega/iraceCarlos/MC_irace`. Read
`PIPELINE.md`, `CURRENT_STATE.md`, and all three notebooks under `notebooks/`.
The notebooks are the source of truth for the current methodology; preserve them
as runnable Colab notebooks and update them rather than replacing their behavior
with documentation alone.

**Do not start irace tuning, elite extraction, MCGB rescoring, or final solver
evaluation. Do not change C++ or regenerate experiment data in this session.**
There are currently no post-fix labels in `input_files/`; use synthetic fixtures
only for software tests, and do not fabricate experimental metrics or predictions.
Pre-fix data may be used only to understand schemas, never to train or report a
new-campaign model.

Context:

- Solver: `MCwGBv7.2_VRNS` commit `c7388d9`, tag `v7.4-fixed`; `IDSEQ` persists for
  the whole run and must be treated as a real parameter.
- Full search space: `RCL in [0.2,1.0]`, `PERT in {1,2,3,4}`, `IDSEQ in [0,23]`.
- Thirteen training instances are listed in `toTune/ALL.tune`.
- Held-out evaluation instances are exactly `c11,c13,c14,c16,c18,c22,a62-DB,a80-DB`.
- Future labels will be `input_files/results_*.csv` and `routes_*.csv`, produced at
  the selected matched budget **B=TMAX=1800 CPU seconds for every instance**.
  Route `TotalDistance` has already been corrected in the parser. Do not use
  `predictedResultsFiles2/` for training.
- The current XGBoost and neural-network notebooks use random row splits and do
  not emit the required prediction table. Merge integration is incomplete.

Work items:

1. Audit the notebooks end to end for execution order, reproducibility, data
   leakage, feature availability at inference, target construction, and Colab
   dependencies. Record notebook/model/environment versions and random seeds.
2. Replace random-row generalisation claims with instance-grouped validation
   (for example leave-one-instance-out or GroupKFold). Keep all rows from one
   instance in one fold. Define how repeated runs are aggregated per
   `(instance, configuration)` without leaking validation information.
3. Ensure inference features for unseen instances are computable without solver
   outcomes. Do not use FO, route outcomes, labels, or target-parameter encodings
   as inference inputs. Verify feature alignment and preprocessing are fitted
   only on training folds.
4. Define and implement XGBoost, Feed Forward, and Merge consistently. Merge must
   use a documented leakage-safe ensemble/stacking procedure, including how its
   training predictions are produced. Compare against at least one predeclared
   non-ML baseline; do not run the solver evaluation to construct it.
5. Add a deterministic export path for `predicted_params.csv` with exactly 24
   rows (8 held-out instances x XGB/Feed Forward/Merge), header
   `instance,model,RCL,PERT,IDSEQ,TMAX`, valid clipped/rounded parameters, and the
   recorded TMAX policy. Validate it with `python3 validate_predictions.py`.
   If real post-fix labels are absent, stop at validating the exporter with
   clearly marked synthetic fixtures outside the repository's experiment dirs.
6. Save or specify model artifacts, hyperparameters, feature lists, seeds,
   dependency versions, data/prediction hashes, and a reproducibility manifest.
7. Add focused automated tests for grouped splits, leakage exclusions, Merge
   fitting, feature alignment, output ranges, and the exact 24-row contract.
   Run only tests that do not launch solver campaigns.
8. Update `PIPELINE.md` and `CURRENT_STATE.md` to describe the implementation
   actually present in the notebooks, including remaining limitations.

Deliver a correctness-focused review, the notebook/test changes, validation
results, and an explicit statement that no experiment/data-generation campaign
was started. Leave final solver execution for a separately authorized session.
