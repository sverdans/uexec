#!/usr/bin/env python3
"""Run the Cartesian product of send_rates, client_counts, and send_payloads."""

import argparse
from datetime import datetime
from html import escape
from itertools import product
from pathlib import Path
import subprocess
import sys

from run_scenario import ROOT, format_count, parse_options, positive_int, run_scenario


TABLE_PERCENTILES = ("p50", "p99", "p99.9", "p99.99")


default_params = {
    "client-cpus": [8],
    "server-cpu": 6,
    "batch-size": 16,
    "repeats": 3,
}

send_rates = {
    100_000: {"send-count": 6_000_000},
    500_000: {"send-count": 30_000_000},
    1_000_000: {"send-count": 60_000_000},
    2_000_000: {"send-count": 120_000_000, "batch-size": 32},
    4_000_000: {"send-count": 240_000_000, "batch-size": 32},
}

client_counts = {
    100: {},
    1_000: {},
    10_000: {"startup-window": 10_000},
}


send_payloads = {
    1024: {},
}


def scenario_options(rate_entry, client_entry, payload_entry, output, repeats=None):
    rate, rate_overrides = rate_entry
    clients, client_overrides = client_entry
    payload, payload_overrides = payload_entry
    params = (
        default_params
        | ({"repeats": repeats} if repeats is not None else {})
        | {"send-rate": rate} | rate_overrides
        | {"clients-count": clients} | client_overrides
        | {"send-payload": payload} | payload_overrides
    )
    directory = (
        f"rate_{params['send-rate']}_clients_{params['clients-count']}_payload_{params['send-payload']}"
    )
    argv = ["--output", str(output / directory)]
    for key, value in params.items():
        values = value if isinstance(value, (tuple, list)) else (value,)
        argv.extend([f"--{key}", *map(str, values)])
    return parse_options(argv)


def format_row(row, best, scenario_cells, graph_cell):
    actual_rate = row.get("actual_rate")
    actual_rate = format_count(actual_rate) if actual_rate is not None else "—"
    values = f'<td>{escape(row["backend"])}</td><td>{escape(actual_rate)}</td>'
    for column, minimum in best.items():
        value = row[column]
        text = f"{value / 1000:.2f}"
        if value == minimum:
            text = f"<strong>{text}</strong>"
        values += f"<td>{text}</td>"
    return f"<tr>{scenario_cells}{values}{graph_cell}</tr>\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, help="new directory for the matrix and report")
    parser.add_argument("--repeats", type=positive_int, help="default runs per backend for this matrix")
    args = parser.parse_args()
    output = args.output
    if output is None:
        stamp = datetime.now().astimezone().strftime("%Y-%m-%d_%H-%M-%S_%f")
        output = ROOT / "benchmark/data" / stamp
    graphs = output / "graphs"
    output.mkdir(parents=True)
    graphs.mkdir()
    print(f"Matrix results: {output}", flush=True)

    failed = False
    columns = (
        "Target rate<br>(msg/s)",
        "Clients",
        "Payload<br>(bytes)",
        "Backend",
        "Actual rate<br>(msg/s)",
        *(f"{name}<br>(µs)" for name in TABLE_PERCENTILES),
        "Graph",
    )

    with (output / "report.md").open("w") as report:
        report.write("# TCP echo\n\nMedian of successful runs per backend.\n\n")
        headings = "".join(f"<th>{title}</th>" for title in columns)
        report.write(f"<table>\n<thead><tr>{headings}</tr></thead>\n<tbody>\n")
        for rate, clients, payload in product(send_rates.items(), client_counts.items(), send_payloads.items()):
            options = scenario_options(rate, clients, payload, output, args.repeats)
            directory = options.output.name
            print(f"\n{directory}", flush=True)
            try:
                rows = run_scenario(options)
            except (OSError, RuntimeError, ValueError, subprocess.CalledProcessError) as error:
                print(f"WARNING: {directory}: {error}", file=sys.stderr)
                failed = True
                break
            rowspan = len(rows)
            scenario_values = (
                format_count(options.send_rate), format_count(options.clients_count), format_count(options.send_payload),
            )
            scenario_cells = "".join(f'<td rowspan="{rowspan}">{value}</td>' for value in scenario_values)
            graph_cell = f'<td rowspan="{rowspan}">'
            thumbnail = options.output / "latency-preview.png"
            image = options.output / "latency.png"
            if thumbnail.is_file() and image.is_file():
                graph = image.rename(graphs / f"{directory}.png")
                thumbnail = thumbnail.rename(graphs / f"{directory}-preview.png")
                href = escape(graph.relative_to(output).as_posix())
                src = escape(thumbnail.relative_to(output).as_posix())
                graph_cell += f'<a href="{href}"><img src="{src}" alt="Latency graph"></a>'
            graph_cell += "</td>"
            percentile_columns = (f"{name}_ns" for name in TABLE_PERCENTILES)
            best = {column: min(row[column] for row in rows) for column in percentile_columns}
            for index, row in enumerate(rows):
                report.write(format_row(row, best, scenario_cells if index == 0 else "", graph_cell if index == 0 else ""))
            report.flush()
        report.write("</tbody>\n</table>\n")
    return int(failed)


if __name__ == "__main__":
    sys.exit(main())
