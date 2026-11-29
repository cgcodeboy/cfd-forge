#!/usr/bin/env python3
"""Tiny CLI for the cfd-forge local control plane."""

import argparse
import json
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "python"))

from cfdforge import APIError, Client  # noqa: E402


def print_json(value):
    print(json.dumps(value, ensure_ascii=False, indent=2))


def main() -> int:
    parser = argparse.ArgumentParser(prog="cfdforge")
    parser.add_argument("--url", default=os.getenv("CFD_API_URL", "http://127.0.0.1:8787"))
    parser.add_argument("--tenant", default=os.getenv("CFD_TENANT", "t-aero"))
    commands = parser.add_subparsers(dest="command", required=True)

    commands.add_parser("health")
    commands.add_parser("simulations")

    create = commands.add_parser("create-simulation")
    create.add_argument("name")
    create.add_argument("--pack", default="外流气动")
    create.add_argument("--mesh", default="2.4M hex")
    create.add_argument("--cores", type=int, default=512)
    create.add_argument("--backend", default="CPU", choices=["CPU", "GPU"])

    submit = commands.add_parser("submit")
    submit.add_argument("simulation_id")
    submit.add_argument("--max-iterations", type=int, default=300)

    jobs = commands.add_parser("jobs")
    jobs.add_argument("--status")

    for name in ("pause", "resume", "cancel", "restart"):
        command = commands.add_parser(name)
        command.add_argument("job_id")

    commands.add_parser("plugins")
    commands.add_parser("sweeps")

    run = commands.add_parser("run-sweep")
    run.add_argument("sweep_id")

    args = parser.parse_args()
    client = Client(args.url, args.tenant)
    try:
        if args.command == "health":
            print_json(client.health())
        elif args.command == "simulations":
            print_json(client.list_simulations())
        elif args.command == "create-simulation":
            print_json(client.create_simulation(args.name, args.pack, args.mesh, args.cores, args.backend))
        elif args.command == "submit":
            print_json(client.submit_job(args.simulation_id, args.max_iterations))
        elif args.command == "jobs":
            print_json(client.list_jobs(args.status))
        elif args.command in ("pause", "resume", "cancel", "restart"):
            method = getattr(client, f"{args.command}_job")
            print_json(method(args.job_id))
        elif args.command == "plugins":
            print_json(client.list_plugins())
        elif args.command == "sweeps":
            print_json(client.list_parameter_sweeps())
        elif args.command == "run-sweep":
            print_json(client.run_parameter_sweep(args.sweep_id))
        return 0
    except APIError as error:
        print(f"{error.code}: {error.message}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
