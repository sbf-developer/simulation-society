"""Model Context Protocol server over stdio, so Claude Code, Claude Desktop, Codex, Cursor and others can run the society."""
import json
import sys

from .server import PORT, connect
from .tools import GUIDE, TOOLS

VERSIONS = ["2025-06-18", "2025-03-26", "2024-11-05"]


def serve(port=PORT, **first):
    hub, joined = connect(port, **first)
    print(f"Simulation Society: {'joined' if joined else 'serving'} http://localhost:{port}", file=sys.stderr, flush=True)
    out = sys.stdout

    def send(m):
        out.write(json.dumps(m) + "\n")
        out.flush()

    for line in sys.stdin:
        if not line.strip():
            continue
        try:
            m = json.loads(line)
        except json.JSONDecodeError:
            send({"jsonrpc": "2.0", "id": None, "error": {"code": -32700, "message": "not JSON"}})
            continue
        if not isinstance(m, dict) or "id" not in m:
            continue  # notifications need no answer
        method, p, reply = m.get("method"), m.get("params") or {}, {"jsonrpc": "2.0", "id": m["id"]}
        if method == "initialize":
            v = p.get("protocolVersion")
            reply["result"] = {"protocolVersion": v if v in VERSIONS else VERSIONS[0], "capabilities": {"tools": {}},
                               "serverInfo": {"name": "simulation-society", "version": "1.0.0"},
                               "instructions": GUIDE + f"\nThe person can watch the world in 3D at http://localhost:{port}"}
        elif method == "ping":
            reply["result"] = {}
        elif method == "tools/list":
            reply["result"] = {"tools": [{"name": n, "description": d, "inputSchema": s} for n, d, s in TOOLS]}
        elif method == "tools/call":
            try:
                r = hub.call(p.get("name"), p.get("arguments"))
                text, bad = r if isinstance(r, str) else json.dumps(r), False
            except Exception as e:
                text, bad = f"{e}", True
            reply["result"] = {"content": [{"type": "text", "text": text}], "isError": bad}
        else:
            reply["error"] = {"code": -32601, "message": f"no method {method}"}
        send(reply)
