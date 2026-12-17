#!/usr/bin/env python3
"""Validate and parse one MCGB stdout log.

The normal mode appends one summary row and its route rows to CSVs. Invalid or
incomplete solver output is rejected before any CSV is modified.

Use --check-only to validate an existing result without writing CSV data.
"""
import argparse
import csv
import os
import re
import sys

ROUTE_RE = re.compile(
    r'^Ruta:\s*(\d+),\s*totalCells:\s*(\d+),\s*totalProduction:\s*(\d+),'
    r'\s*totalDistance\s*:\s*(-?[0-9]+(?:\.[0-9]+)?)'
)
# The per-route value in "Muestra Ruta Ordenada" is the actual route distance.
# The totalDistance printed in "Ruta:" is cumulative across routes in the
# current solver and must not be used as a per-route feature.
ROUTE_DETAIL_RE = re.compile(
    r'^Muestra Ruta Ordenada\s+(\d+)\s+\[(-?[0-9]+(?:\.[0-9]+)?)/'
)
LITERS_RE = re.compile(r'(\d+)\s+litros\s+de\s+leche\s+(\d+)\s+llegan\s+en\s+Camion\s+(\d+)')


def last(pattern, text, group=1):
    found = re.findall(pattern, text)
    return found[-1] if found else 'NA'


def consistency_errors(text):
    """Return solver consistency failures even if it prints Solution checked!."""
    errors = []
    for line in text.splitlines():
        if (
            'ERROR' in line
            or 'No se recoge toda la leche' in line
            or re.search(r'La granja:\s*\d+\s+no es visitada!', line)
            or 'FUE VISITADA MAS DE UNA VEZ' in line
        ):
            errors.append(line.strip())
    return errors


def validation_errors(summary, routes, text):
    errors = consistency_errors(text)
    if 'Solution checked!' not in text:
        errors.append('missing Solution checked! completion marker')
    for field in ('FO', 'TransportCost', 'MilkRevenue'):
        if summary[field] == 'NA':
            errors.append(f'missing {field}')
    if not routes:
        errors.append('no route rows found')
    for route in routes:
        if route['TotalDistance'] == 'NA':
            errors.append(f"missing per-route distance for route {route['RouteID']}")
        if route['MilkType'] == 'NA' or route['TruckID'] == 'NA':
            errors.append(f"missing milk type/truck for route {route['RouteID']}")
    return errors


def parse(path):
    with open(path, 'r', errors='replace') as fh:
        lines = fh.readlines()
    text = ''.join(lines)

    route_distances = {}
    for line in lines:
        match = ROUTE_DETAIL_RE.match(line.strip())
        if match:
            route_distances[match.group(1)] = match.group(2)

    routes = []
    for i, line in enumerate(lines):
        match = ROUTE_RE.match(line.strip())
        if not match:
            continue
        route_id, cells, production, _cumulative_distance = match.groups()
        milk_type = truck_id = 'NA'
        # The liters line is usually 1-2 lines below; stop at the next route.
        for follow in lines[i + 1:i + 5]:
            liters_match = LITERS_RE.search(follow)
            if liters_match:
                milk_type, truck_id = liters_match.group(2), liters_match.group(3)
                break
            if ROUTE_RE.match(follow.strip()):
                break
        routes.append({
            'RouteID': route_id,
            'TotalCells': cells,
            'TotalProduction': production,
            'TotalDistance': route_distances.get(route_id, 'NA'),
            'MilkType': milk_type,
            'TruckID': truck_id,
        })

    summary = {
        'FO': last(r'F\.O\.\s*=\s*(-?[0-9.]+)', text),
        'TransportCost': last(r'COSTO_TPTE\s*=\s*(-?[0-9.]+)', text),
        'MilkRevenue': last(r'INGRESO_LECHE\s*=\s*(-?[0-9.]+)', text),
        'LongestRoute': last(r'La ruta m[aá]s larga es la ruta:\s*(\d+)', text),
        'LongestRouteStops': last(r'La ruta m[aá]s larga es la ruta:\s*\d+\s+que tiene:\s*(\d+)', text),
        'ShortestRoute': last(r'La ruta m[aá]s corta es la ruta:\s*(\d+)', text),
        'ShortestRouteStops': last(r'La ruta m[aá]s corta es la ruta:\s*\d+\s+que tiene:\s*(\d+)', text),
        'Routes': str(len(routes)),
        'TotalProduction': str(sum(int(route['TotalProduction']) for route in routes)),
        'Valid': 'FALSE',
    }
    summary['Valid'] = 'FALSE' if validation_errors(summary, routes, text) else 'TRUE'
    return summary, routes


def append_csv(path, fieldnames, row):
    exists = os.path.exists(path) and os.path.getsize(path) > 0
    with open(path, 'a', newline='') as fh:
        writer = csv.DictWriter(fh, fieldnames=fieldnames, lineterminator='\n')
        if not exists:
            writer.writeheader()
        writer.writerow(row)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('output_file')
    parser.add_argument('--check-only', action='store_true',
                        help='validate solver output without writing CSV data')
    parser.add_argument('--seed')
    parser.add_argument('--config-id')
    parser.add_argument('--rcl')
    parser.add_argument('--pert')
    parser.add_argument('--idseq')
    parser.add_argument('--elapsed')
    parser.add_argument('--run-csv')
    parser.add_argument('--routes-csv')
    args = parser.parse_args()

    with open(args.output_file, 'r', errors='replace') as fh:
        text = fh.read()
    summary, routes = parse(args.output_file)
    errors = validation_errors(summary, routes, text)
    if errors:
        print(f'INVALID MCGB output: {args.output_file}', file=sys.stderr)
        for error in errors:
            print(f'  - {error}', file=sys.stderr)
        return 1
    if args.check_only:
        return 0

    option_names = ('seed', 'config_id', 'rcl', 'pert', 'idseq', 'elapsed',
                    'run_csv', 'routes_csv')
    missing = [name.replace('_', '-') for name in option_names
               if getattr(args, name) is None]
    if missing:
        parser.error('required unless --check-only: ' + ', '.join('--' + name for name in missing))

    meta = {
        'Seed': args.seed,
        'ConfigID': args.config_id,
        'RCL': args.rcl,
        'PERT': args.pert,
        'IDSEQ': args.idseq,
        'ExecutionTime': args.elapsed,
    }
    summary.update(meta)
    run_fields = ['Seed', 'ConfigID', 'RCL', 'PERT', 'IDSEQ', 'FO',
                  'TransportCost', 'MilkRevenue', 'ExecutionTime',
                  'LongestRoute', 'LongestRouteStops', 'ShortestRoute',
                  'ShortestRouteStops', 'Routes', 'TotalProduction', 'Valid']
    append_csv(args.run_csv, run_fields, summary)

    route_fields = ['Seed', 'ConfigID', 'RCL', 'PERT', 'IDSEQ', 'RouteID',
                    'TotalCells', 'TotalProduction', 'TotalDistance',
                    'MilkType', 'TruckID']
    meta_routes = {key: meta[key] for key in ('Seed', 'ConfigID', 'RCL', 'PERT', 'IDSEQ')}
    for route in routes:
        row = dict(meta_routes)
        row.update(route)
        append_csv(args.routes_csv, route_fields, row)
    return 0


if __name__ == '__main__':
    sys.exit(main())
