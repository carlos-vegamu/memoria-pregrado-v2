#!/usr/bin/env python3
"""Extract completed, post-fix irace elites into atomic per-instance files.

By default every expected seed must have exactly one completed race log. This
prevents silently mixing TANDA variants or generating labels from partial and
pre-fix campaigns. Archived multi-TANDA inspection can be enabled explicitly
with ALLOW_MULTIPLE_TANDA=1, but the post-fix objective-sign check still applies.
"""
import os
import re
import sys
import tempfile

RESPALDOS_ROOT = os.environ.get("RESPALDOS_ROOT", ".")
OUTPUT_DIR = os.environ.get("OUTPUT_DIR", "input_files")
TOP_N = int(os.environ.get("TOP_N", "3"))
ALLOW_MULTIPLE_TANDA = os.environ.get("ALLOW_MULTIPLE_TANDA", "0") == "1"
SEEDS = [129, 137, 279, 672, 195, 666, 429, 762, 821, 483,
         999, 729, 318, 349, 287, 241, 476, 555, 581, 573]
INSTANCES = ["c1", "c3", "c4", "c5", "c6", "c8", "c9", "c12", "c15",
             "c50-DB", "c75-DB", "a55-DB", "a61-DB"]
NUMBER_RE = r'[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?'


class ExtractionError(RuntimeError):
    pass


def parse_config_line(line):
    """Parse an elite row from the full RCL/PERT/IDSEQ search space."""
    tokens = line.split()
    if len(tokens) < 4:
        return None
    try:
        config_id = int(tokens[0])
        rcl = float(tokens[1])
        pert = int(tokens[2])
        idseq = int(tokens[3])
    except ValueError:
        return None
    return config_id, rcl, pert, idseq


def extract_best_results(file_path):
    with open(file_path, 'r', errors='replace') as file:
        content = file.read()

    if '# Best configurations (' not in content or '# Total CPU user time:' not in content:
        raise ExtractionError(f'incomplete irace log (no normal completion block): {file_path}')

    mean_matches = re.findall(
        rf'Best-so-far configuration:\s+\d+\s+mean value:\s+({NUMBER_RE})', content)
    if not mean_matches:
        raise ExtractionError(f'no numeric best-so-far means found: {file_path}')
    mean_values = {}
    for match in re.finditer(
            rf'Best-so-far configuration:\s+(\d+)\s+mean value:\s+({NUMBER_RE})', content):
        config_id = int(match.group(1))
        value = float(match.group(2))
        if value > 0:
            raise ExtractionError(
                f'positive irace mean {value} in {file_path}; this is pre-fix or incorrectly signed data')
        mean_values[config_id] = value
    if not any(value < 0 for value in mean_values.values()):
        raise ExtractionError(f'no negative post-fix objective means found: {file_path}')

    elite_sections = re.findall(r'Elite configurations.*?(?=\n\n|\Z)', content, re.DOTALL)
    if not elite_sections:
        raise ExtractionError(f'no elite configurations found: {file_path}')

    elite_configs = []
    for line in elite_sections[-1].split('\n'):
        config = parse_config_line(line)
        if config is not None:
            elite_configs.append(config)
            if len(elite_configs) >= TOP_N:
                break
    if not elite_configs:
        raise ExtractionError(f'could not parse elite configurations: {file_path}')

    result = []
    for id_, rcl, pert, idseq in elite_configs:
        mean_value = mean_values.get(id_, 'N/A')
        result.append(f"{id_} RCL {rcl:.4f} PERT {pert} IDSEQ {idseq} + mean value {mean_value}")
    return '\n'.join(result)


def matching_log_files(folder, instance, seed):
    pattern = re.compile(rf'IRACE_{re.escape(instance)}_{seed}\.out(?:_(\d+))?\.log$')
    matches = [name for name in os.listdir(folder) if pattern.fullmatch(name)]
    matches.sort(key=lambda name: int(re.search(r'_(\d+)\.log$', name).group(1))
                 if re.search(r'_(\d+)\.log$', name) else 0)
    if not matches:
        raise ExtractionError(f'no completed log candidates for seed {seed}, instance {instance} in {folder}')
    if len(matches) > 1 and not ALLOW_MULTIPLE_TANDA:
        raise ExtractionError(
            f'multiple TANDA variants for seed {seed}, instance {instance}: {matches}; '
            'use a clean campaign directory or set ALLOW_MULTIPLE_TANDA=1 explicitly')
    return matches


def extract_seed_results(folder, instance, seed):
    lines = [f'Results from Seed {seed}:']
    for filename in matching_log_files(folder, instance, seed):
        file_path = os.path.join(folder, filename)
        variant = re.search(r'_(\d+)\.log$', filename)
        label = f'File variant {variant.group(1)}' if variant else 'Main file'
        lines.append(f'From {filename} ({label}):')
        lines.append(extract_best_results(file_path))
        lines.append('')
    return '\n'.join(lines)


def build_outputs():
    if TOP_N <= 0:
        raise ExtractionError('TOP_N must be positive')
    outputs = {}
    for instance in INSTANCES:
        lines = [f'Best Results for Instance {instance}', '']
        for seed in SEEDS:
            folder = os.path.join(RESPALDOS_ROOT, f'Respaldos_S{seed}')
            if not os.path.isdir(folder):
                raise ExtractionError(f'missing race directory: {folder}')
            lines.append(extract_seed_results(folder, instance, str(seed)))
            lines.append('')
        outputs[instance] = '\n'.join(lines)
    return outputs


def write_outputs_atomically(outputs):
    os.makedirs(OUTPUT_DIR, exist_ok=True)
    temporary_paths = []
    try:
        for instance, content in outputs.items():
            destination = os.path.join(OUTPUT_DIR, f'all_best_results_{instance}.txt')
            with tempfile.NamedTemporaryFile(
                    mode='w', dir=OUTPUT_DIR, prefix=f'.all_best_results_{instance}.',
                    suffix='.tmp', delete=False) as output_file:
                temporary_paths.append(output_file.name)
                output_file.write(content)
                output_file.write('\n')
                temporary_destination = output_file.name
            os.replace(temporary_destination, destination)
            temporary_paths.remove(temporary_destination)
            print(f'All results for instance {instance} written to {destination}')
    finally:
        for path in temporary_paths:
            try:
                os.unlink(path)
            except FileNotFoundError:
                pass


def main():
    try:
        outputs = build_outputs()
        write_outputs_atomically(outputs)
    except (ExtractionError, OSError, ValueError) as error:
        print(f'ERROR: {error}', file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
