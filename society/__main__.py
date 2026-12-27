import argparse
import json
import sys
import time
import webbrowser


def main():
    from .core import PROFILES
    ap = argparse.ArgumentParser(prog="python -m society", description="Simulation Society: govern, inhabit and experiment on an artificial society.")
    sub = ap.add_subparsers(dest="cmd")

    def world(p):
        p.add_argument("--profile", default="balanced", choices=list(PROFILES))
        p.add_argument("--population", type=int, default=5000)
        p.add_argument("--seed", type=int, default=1)
        p.add_argument("--port", type=int, default=8765)

    p = sub.add_parser("serve", help="open the 3D world in the browser (default)")
    world(p); p.add_argument("--no-browser", action="store_true")
    p = sub.add_parser("mcp", help="run as an MCP server for Claude Code and other agents")
    world(p)
    p = sub.add_parser("tool", help='call one tool, e.g.: tool set_policy "{\\"levers\\": {\\"ubi\\": 0.2}}" (works on the running server)')
    p.add_argument("name", nargs="?"); p.add_argument("args", nargs="?", default="{}"); p.add_argument("--port", type=int, default=8765)
    p = sub.add_parser("experiment", help="run an experiment file")
    p.add_argument("file"); p.add_argument("--out", help="write all results as JSON"); p.add_argument("--csv", help="write one row per run and arm")
    p = sub.add_parser("govern", help="let an AI model run the country through its API")
    p.add_argument("goal")
    p.add_argument("--turns", type=int, default=30)
    q = sub.add_parser("inhabit", help="let an AI model decide for a few citizens")
    q.add_argument("--people", type=int, default=6); q.add_argument("--months", type=int, default=12); q.add_argument("--every", type=int, default=3); q.add_argument("--query", default="age>18")
    for x in (p, q):
        world(x); x.add_argument("--provider", default="anthropic"); x.add_argument("--model"); x.add_argument("--base-url")
    p = sub.add_parser("validate", help="check the model against published evidence")
    p.add_argument("--quick", action="store_true"); p.add_argument("--out")
    argv = sys.argv[1:] or ["serve"]
    a = ap.parse_args(argv)
    first = {k: getattr(a, k) for k in ("profile", "population", "seed") if hasattr(a, k)}

    if a.cmd == "serve":
        from .server import connect
        hub, joined = connect(a.port, **first)
        url = f"http://localhost:{a.port}"
        print(f"Simulation Society is {'already running' if joined else 'running'} at {url}")
        if not a.no_browser:
            webbrowser.open(url)
        if joined:
            return
        print("Press Ctrl+C to stop.")
        try:
            while True:
                time.sleep(3600)
        except KeyboardInterrupt:
            pass
    elif a.cmd == "mcp":
        from .mcp import serve
        serve(a.port, **first)
    elif a.cmd == "tool":
        from .server import RemoteHub
        from .tools import TOOLS
        if not a.name:
            for n, d, s in TOOLS:
                print(f"{n}\n    {d}\n    arguments: {json.dumps(s['properties'])}")
            return
        try:
            hub = RemoteHub(a.port)
        except OSError:
            sys.exit("No world is running. Start one first: python -m society serve")
        try:
            r = hub.call(a.name, json.loads(a.args))
        except ValueError as e:
            sys.exit(f"Error: {e}")
        print(r if isinstance(r, str) else json.dumps(r, indent=1))
    elif a.cmd == "experiment":
        from . import experiment as ex
        r = ex.run(ex.load(a.file), progress=lambda i, n: print(f"  replicate {i} of {n}", file=sys.stderr, flush=True))
        print(ex.table(r))
        if a.out:
            json.dump(r, open(a.out, "w", encoding="utf-8"), indent=1)
        if a.csv:
            import csv
            ms = list(next(iter(r["runs"][0].values())))
            with open(a.csv, "w", newline="", encoding="utf-8") as f:
                c = csv.writer(f)
                c.writerow(["replicate", "arm", *ms])
                for i, run in enumerate(r["runs"]):
                    for arm, v in run.items():
                        c.writerow([i + 1, arm, *[v[m] for m in ms]])
    elif a.cmd in ("govern", "inhabit"):
        from . import agent
        from .server import connect
        model = agent.Model(a.provider, a.model, a.base_url)
        hub, _ = connect(a.port, **first)
        print(f"Watch it live at http://localhost:{a.port}")
        if a.cmd == "govern":
            agent.govern(hub, model, a.goal, a.turns)
        else:
            agent.inhabit(hub, model, a.people, a.months, a.every, a.query)
    elif a.cmd == "validate":
        from .validate import main as run
        run(a.quick, a.out)
    else:
        ap.print_help()


if __name__ == "__main__":
    main()
