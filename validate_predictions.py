#!/usr/bin/env python3
"""Validate the complete 8-instance x 3-model evaluation table.

Expected header (exactly these six columns):
    instance,model,RCL,PERT,IDSEQ,TMAX
"""
import csv
import math
import os
import sys
from collections import Counter

FIELDS = ["instance", "model", "RCL", "PERT", "IDSEQ", "TMAX"]
MODELS = {"XGB", "Feed Forward", "Merge"}
EXPECTED_INSTANCES = {"c11", "c13", "c14", "c16", "c18", "c22", "a62-DB", "a80-DB"}
INSTANCES_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "Instances")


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
            if instance != row["instance"] or model != row["model"]:
                fail = f"line {line_no}: instance/model have leading or trailing whitespace"
                errors.append(fail)
            if not instance:
                errors.append(f"line {line_no}: empty instance")
                continue
            if not os.path.isfile(os.path.join(INSTANCES_DIR, f"instancia{instance}.mcgb")):
                errors.append(f"line {line_no}: unknown instance '{instance}'")
            if model not in MODELS:
                errors.append(f"line {line_no}: invalid model '{model}'")
            try:
                rcl = float(row["RCL"])
                pert = int(row["PERT"])
                idseq = int(row["IDSEQ"])
                tmax = int(row["TMAX"])
            except (TypeError, ValueError):
                errors.append(f"line {line_no}: RCL/PERT/IDSEQ/TMAX must be numeric")
                continue
            if not math.isfinite(rcl) or not 0.2 <= rcl <= 1.0:
                errors.append(f"line {line_no}: RCL={rcl} must be finite and inside [0.2, 1.0]")
            if not 1 <= pert <= 4:
                errors.append(f"line {line_no}: PERT={pert} outside [1, 4]")
            if not 0 <= idseq <= 23:
                errors.append(f"line {line_no}: IDSEQ={idseq} outside [0, 23]")
            if tmax <= 0:
                errors.append(f"line {line_no}: TMAX={tmax} must be positive")
            rows.append((instance, model))

    counts = Counter(rows)
    for key, count in sorted(counts.items()):
        if count > 1:
            errors.append(f"duplicate row for {key}")

    actual_instances = {instance for instance, _model in rows}
    for instance in sorted(EXPECTED_INSTANCES - actual_instances):
        errors.append(f"missing evaluation instance '{instance}'")
    for instance in sorted(actual_instances - EXPECTED_INSTANCES):
        errors.append(f"unexpected instance '{instance}' (not in the held-out evaluation set)")
    for instance in sorted(EXPECTED_INSTANCES & actual_instances):
        actual_models = {model for row_instance, model in rows if row_instance == instance}
        missing_models = MODELS - actual_models
        if missing_models:
            errors.append(f"instance '{instance}' is missing models: {sorted(missing_models)}")
    if len(rows) != len(EXPECTED_INSTANCES) * len(MODELS):
        errors.append(f"expected exactly {len(EXPECTED_INSTANCES) * len(MODELS)} rows, got {len(rows)}")

    if errors:
        print("INVALID predictions table:")
        for error in errors:
            print(f"  - {error}")
        return 1

    print(f"OK: {len(rows)} rows, {len(actual_instances)} instances, {len(MODELS)} models")
    return 0


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("usage: validate_predictions.py <predicted_params.csv>", file=sys.stderr)
        sys.exit(2)
    try:
        sys.exit(main(sys.argv[1]))
    except OSError as error:
        print(f"error: {error}", file=sys.stderr)
        sys.exit(1)
