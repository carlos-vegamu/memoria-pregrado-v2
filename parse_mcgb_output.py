#!/usr/bin/env python3
"""Parse one MCGB stdout log and append one summary row + route rows to CSVs.

Usage:
  parse_mcgb_output.py OUTPUT_FILE --seed S --config-id ID --rcl R --pert P \
      --idseq Q --elapsed E --run-csv RUNS.csv --routes-csv ROUTES.csv

Only the *final* scalar values are used (MCGB prints F.O. / cost / revenue every
time the incumbent improves). Route blocks look like:

  Ruta: 1, totalCells: 195401, totalProduction: 27940, totalDistance : 165
  ...
  27940 litros de leche 2 llegan en Camion 1
"""
import argparse
import csv
import os
import re
import sys

ROUTE_RE = re.compile(
    r'^Ruta:\s*(\d+),\s*totalCells:\s*(\d+),\s*totalProduction:\s*(\d+),'
    r'\s*totalDistance\s*:\s*(\d+)'
)
LITERS_RE = re.compile(r'(\d+)\s+litros\s+de\s+leche\s+(\d+)\s+llegan\s+en\s+Camion\s+(\d+)')
LONGEST_RE = re.compile(r'La ruta m[aá]s larga es la ruta:\s*(\d+)\s+que tiene:\s*(\d+)')
SHORTEST_RE = re.compile(r'La ruta m[aá]s corta es la ruta:\s*(\d+)\s+que tiene:\s*(\d+)')


def last(pattern, text, group=1):
    found = re.findall(pattern, text)
    return found[-1] if found else 'NA'


def parse(path):
    with open(path, 'r', errors='replace') as fh:
        lines = fh.readlines()
    text = ''.join(lines)

    routes = []
    for i, line in enumerate(lines):
        m = ROUTE_RE.match(line.strip())
        if not m:
            continue
        route_id, cells, production, distance = m.groups()
        milk_type = truck_id = 'NA'
        # The liters line is usually 1-2 lines below; stop at the next route.
        for follow in lines[i + 1:i + 5]:
            lm = LITERS_RE.search(follow)
            if lm:
                milk_type, truck_id = lm.group(2), lm.group(3)
                break
            if ROUTE_RE.match(follow.strip()):
                break
        routes.append({
            'RouteID': route_id,
            'TotalCells': cells,
            'TotalProduction': production,
            'TotalDistance': distance,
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
        'TotalProduction': str(sum(int(r['TotalProduction']) for r in routes)),
        'Valid': 'TRUE' if 'Solution checked!' in text else 'FALSE',
    }
    return summary, routes


def append_csv(path, fieldnames, row):
    exists = os.path.exists(path) and os.path.getsize(path) > 0
    with open(path, 'a', newline='') as fh:
        writer = csv.DictWriter(fh, fieldnames=fieldnames, lineterminator='\n')
        if not exists:
            writer.writeheader()
        writer.writerow(row)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('output_file')
    ap.add_argument('--seed', required=True)
    ap.add_argument('--config-id', required=True)
    ap.add_argument('--rcl', required=True)
    ap.add_argument('--pert', required=True)
    ap.add_argument('--idseq', required=True)
    ap.add_argument('--elapsed', required=True)
    ap.add_argument('--run-csv', required=True)
    ap.add_argument('--routes-csv', required=True)
    args = ap.parse_args()

    summary, routes = parse(args.output_file)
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
    meta_routes = {k: meta[k] for k in ('Seed', 'ConfigID', 'RCL', 'PERT', 'IDSEQ')}
    for route in routes:
        row = dict(meta_routes)
        row.update(route)
        append_csv(args.routes_csv, route_fields, row)


if __name__ == '__main__':
    sys.exit(main())
