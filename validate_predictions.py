#!/usr/bin/env python3
"""Validate the predictions table produced by the Colab pipeline.

Expected header (exactly these six columns):
    instance,model,RCL,PERT,IDSEQ,TMAX

Example:
    python3 validate_predictions.py predicted_params.csv
"""
import csv
import os
import sys

FIELDS = ["instance", "model", "RCL", "PERT", "IDSEQ", "TMAX"]
MODELS = {"XGB", "Feed Forward", "Merge"}
INSTANCES_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "Instances")


def fail(errors, message):
    errors.append(message)


def main(path):
    errors = []
    rows = []
    with open(path, newline="") as fh:
        reader = csv.DictReader(fh)
        if reader.fieldnames != FIELDS:
            print(f"error: header must be {','.join(FIELDS)}")
            print(f"       got: {','.join(reader.fieldnames or [])}")
            return 1
        for line_no, row in enumerate(reader, start=2):
            instance = row["instance"].strip()
            model = row["model"].strip()
            if not instance:
                fail(errors, f"line {line_no}: empty instance")
                continue
            if not os.path.isfile(os.path.join(INSTANCES_DIR, f"instancia{instance}.mcgb")):
                fail(errors, f"line {line_no}: unknown instance '{instance}' "
                             f"(expected Instances/instancia{instance}.mcgb)")
            if model not in MODELS:
                fail(errors, f"line {line_no}: model must be one of {sorted(MODELS)}, got '{model}'")
            try:
                rcl = float(row["RCL"])
                pert = int(row["PERT"])
                idseq = int(row["IDSEQ"])
                tmax = int(row["TMAX"])
            except ValueError:
                fail(errors, f"line {line_no}: RCL/PERT/IDSEQ/TMAX must be numeric")
                continue
            if not 0.2 <= rcl <= 1.0:
                fail(errors, f"line {line_no}: RCL={rcl} outside [0.2, 1.0]")
            if not 1 <= pert <= 4:
                fail(errors, f"line {line_no}: PERT={pert} outside [1, 4]")
            if not 0 <= idseq <= 23:
                fail(errors, f"line {line_no}: IDSEQ={idseq} outside [0, 23]")
            if tmax <= 0:
                fail(errors, f"line {line_no}: TMAX={tmax} must be positive")
            rows.append((instance, model))

    duplicates = {key for key in rows if rows.count(key) > 1}
    for instance, model in sorted(duplicates):
        fail(errors, f"duplicate row for ({instance}, {model})")

    by_instance = {}
    for instance, model in rows:
        by_instance.setdefault(instance, set()).add(model)
    for instance, models in sorted(by_instance.items()):
        missing = MODELS - models
        if missing:
            fail(errors, f"instance '{instance}' is missing models: {sorted(missing)}")

    if errors:
        print("INVALID predictions table:")
        for error in errors:
            print(f"  - {error}")
        return 1

    print(f"OK: {len(rows)} rows, "
          f"{len({i for i, _ in rows})} instances, "
          f"{len({m for _, m in rows})} models")
    return 0


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("usage: validate_predictions.py <predicted_params.csv>", file=sys.stderr)
        sys.exit(2)
    sys.exit(main(sys.argv[1]))
