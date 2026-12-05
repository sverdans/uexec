#!/usr/bin/env python3
"""Compare the three TCP echo backends for one scenario."""

import argparse
import csv
import json
from math import log10
import os
from pathlib import Path
import resource
from statistics import median
import subprocess
import sys
import time

from matplotlib.backends.backend_agg import FigureCanvasAgg
from matplotlib.figure import Figure


ROOT = Path(__file__).resolve().parents[2]
BACKENDS = {
    "uexec": ("#1B7F5E", "o"),
    "asio_epoll": ("#2858A6", "^"),
    "asio_uring": ("#C46418", "v"),
}
PERCENTILES = ("p50", "p90", "p95", "p99", "p99.9", "p99.99", "p99.999", "p99.9999")
PERCENTILE_COLUMNS = tuple(f"{name}_ns" for name in PERCENTILES)
GRAPH_PERCENTILES = PERCENTILES


def format_count(value):
    return f"{round(value):,}".replace(",", "'")


def positive_int(value):
    count = int(value)
    if count < 1:
        raise argparse.ArgumentTypeError("must be at least 1")
    return count


def parse_options(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    server = parser.add_argument_group("server")
    server.add_argument("--server-addr", default="127.0.0.1")
    server.add_argument("--server-port", type=int, default=8888)
    server.add_argument("--server-cpu", type=int)

    client = parser.add_argument_group("generator")
    client.add_argument("--client-cpus", type=int, nargs="+", required=True)
    client.add_argument("--clients-count", "--client-count", type=int, default=1)
    client.add_argument("--send-rate", "--client-send-rate", type=float, required=True)
    client.add_argument("--send-count", "--client-send-count", type=int, required=True)
    client.add_argument("--send-payload", "--client-send-payload", type=int, default=64)
    client.add_argument("--batch-size", "--client-batch-size", type=int, default=16)
    client.add_argument("--startup-window", "--client-startup-window", type=int, default=5000)
    client.add_argument("--client-timeout", type=float, default=300)

    parser.add_argument("--repeats", type=positive_int, default=6, help="runs per backend (default: %(default)s)")
    parser.add_argument("--bin-dir", type=Path, default=ROOT / "build/benchmark")
    parser.add_argument("--output", type=Path, required=True)
    return parser.parse_args(argv)


def wait_for_server(server, log_path):
    deadline = time.monotonic() + 10
    with log_path.open() as log:
        while server.poll() is None and time.monotonic() < deadline:
            if any(line.startswith("listening on ") for line in log):
                return
            time.sleep(0.02)
    raise RuntimeError("server did not start listening")


def run_backend(options, backend, report_path, env):
    bin_dir = options.bin_dir.resolve()
    server = [
        "stdbuf", "-oL", bin_dir / f"tcp_echo_{backend}",
        "--listen", options.server_addr, "--port", str(options.server_port),
    ]
    if options.server_cpu is not None:
        server.extend(["--cpu", str(options.server_cpu)])

    client = [
        bin_dir / "benchmark",
        "--addr", options.server_addr,
        "--port", str(options.server_port),
        "--clients-count", str(options.clients_count),
        "--send-rate", str(options.send_rate),
        "--send-count", str(options.send_count),
        "--send-payload", str(options.send_payload),
        "--batch-size", str(options.batch_size),
        "--startup-window", str(options.startup_window),
        "--cpus", *map(str, options.client_cpus),
        "--report-json", report_path,
    ]
    server_log = options.output / f"{backend}_server.log"
    client_log = options.output / f"{backend}_client.log"
    with server_log.open("w") as log:
        process = subprocess.Popen(server, stdout=log, stderr=subprocess.STDOUT, env=env)
    try:
        wait_for_server(process, server_log)
        with client_log.open("w") as log:
            result = subprocess.run(
                client, stdout=log, stderr=subprocess.STDOUT, env=env, timeout=options.client_timeout,
            )
        error = ""
        if result.returncode:
            error = f"generator exited with status {result.returncode}"
        elif process.poll() is not None:
            error = f"server exited with status {process.returncode}"
        return error
    finally:
        if process.poll() is None:
            process.terminate()
            try:
                process.wait(timeout=3)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()


def read_report(path):
    report = json.loads(path.read_text())
    metrics = report["metrics"]
    latencies = report["latency_ns"]
    return {
        "received": metrics["received"],
        "missed": metrics["missed"],
        "actual_rate": metrics["actual_rate"],
        **{f"{name}_ns": latencies[name] for name in PERCENTILES},
    }


def plot_latency(options, rows):
    plotted = [row for row in rows if not row["error"] and row.get(PERCENTILE_COLUMNS[-1]) is not None]
    if not plotted:
        return
    fig = Figure(figsize=(12, 7.5), layout="constrained")
    FigureCanvasAgg(fig)
    ax = fig.subplots()
    x = [-log10(1 - float(p[1:]) / 100) for p in GRAPH_PERCENTILES]
    for row in plotted:
        backend = row["backend"]
        color, marker = BACKENDS[backend]
        ax.plot(
            x, [row[f"{p}_ns"] / 1000 for p in GRAPH_PERCENTILES],
            color=color, marker=marker, linewidth=1.6, markersize=5,
            label=f'{backend}: {format_count(row["actual_rate"])} msg/s',
        )
    ax.set(
        title=(
            f"TCP echo: {format_count(options.send_rate)} msg/s, "
            f"{format_count(options.clients_count)} connections, {format_count(options.send_payload)} B payload, "
            f"batch {options.batch_size}, {options.repeats} run(s)"
        ),
        xlabel="Latency percentile",
        ylabel="Round-trip latency (µs)",
        yscale="log",
    )
    ax.set_xticks(x, GRAPH_PERCENTILES, rotation=-25, ha="left")
    ax.grid(color="#d0d0d0", linestyle=":", linewidth=0.8)
    ax.set_axisbelow(True)
    legend = ax.legend(loc="upper left")
    fig.savefig(options.output / "latency.png", dpi=100)

    legend.remove()
    ax.set(title="", xlabel="", ylabel="")
    fig.savefig(options.output / "latency-preview.png", dpi=20)


RESULT_COLUMNS = ("backend", "send_rate", "received", "missed", "actual_rate", *PERCENTILE_COLUMNS, "error")


def run_repeat(options, order, env, repeat):
    rows = []
    with (options.output / "percentiles.csv").open("w", newline="") as summary:
        writer = csv.DictWriter(summary, RESULT_COLUMNS)
        writer.writeheader()
        for backend in order:
            print(f"{backend}: {options.send_rate:g} msg/s", flush=True)
            row = {"backend": backend, "send_rate": options.send_rate, "error": ""}
            try:
                report_path = options.output / f"{backend}_report.json"
                row["error"] = run_backend(options, backend, report_path, env)
                if not row["error"] or report_path.is_file():
                    row.update(read_report(report_path))
                if not row["error"] and (row["missed"] != 0 or row["received"] != options.send_count):
                    raise ValueError("not all responses were received")
            except (OSError, RuntimeError, ValueError, KeyError, TypeError, subprocess.TimeoutExpired) as error:
                if not row["error"]:
                    row["error"] = str(error)
            writer.writerow(row)
            summary.flush()
            if row["error"]:
                raise RuntimeError(f"repeat {repeat}/{options.repeats}, {backend}: {row['error']}")
            rows.append(row)
    return rows


def run_scenario(options):
    options.output.mkdir(parents=True)
    (options.output / "params.json").write_text(json.dumps(vars(options), default=str, indent=2) + "\n")
    soft, hard = resource.getrlimit(resource.RLIMIT_NOFILE)
    needed = options.clients_count + 64
    if soft != resource.RLIM_INFINITY and soft < needed:
        resource.setrlimit(resource.RLIMIT_NOFILE, (needed, hard))

    env = {**os.environ, "LC_ALL": "C"}
    backends = tuple(BACKENDS)
    runs = {backend: [] for backend in backends}
    for repeat in range(1, options.repeats + 1):
        repeat_options = options
        if options.repeats > 1:
            directory = options.output / f"repeat-{repeat:02d}"
            directory.mkdir()
            repeat_options = argparse.Namespace(**(vars(options) | {"output": directory}))
            print(f"Repeat {repeat}/{options.repeats}", flush=True)
        shift = (repeat - 1) % len(backends)
        order = backends[shift:] + backends[:shift]
        for row in run_repeat(repeat_options, order, env, repeat):
            runs[row["backend"]].append(row)

    rows = []
    for results in runs.values():
        row = results[0].copy()
        for column in ("actual_rate", *PERCENTILE_COLUMNS):
            row[column] = median(part[column] for part in results)
        rows.append(row | {"successful_runs": len(results), "runs": options.repeats})

    with (options.output / "percentiles.csv").open("w", newline="") as summary:
        writer = csv.DictWriter(summary, (*RESULT_COLUMNS, "successful_runs", "runs"))
        writer.writeheader()
        writer.writerows(rows)
    plot_latency(options, rows)
    return rows


if __name__ == "__main__":
    try:
        run_scenario(parse_options())
    except (OSError, RuntimeError, ValueError, subprocess.CalledProcessError) as error:
        sys.exit(f"WARNING: {error}")
