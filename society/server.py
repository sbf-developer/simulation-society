"""Local web server: serves the 3D viewer and shares the worlds with it. Only this computer can reach it."""
import json
import mimetypes
import threading
import traceback
import urllib.parse
import urllib.request
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

VIEWER = Path(__file__).parent.parent / "viewer"
PORT = 8765


def make_handler(hub, port):
    allowed = {f"localhost:{port}", f"127.0.0.1:{port}"}

    class Handler(BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"

        def log_message(self, *a):
            pass

        def reply(self, code, body, kind="application/json"):
            data = body if isinstance(body, bytes) else json.dumps(body).encode()
            self.send_response(code)
            self.send_header("Content-Type", kind)
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Cache-Control", "no-store")
            self.send_header("X-Content-Type-Options", "nosniff")
            self.end_headers()
            self.wfile.write(data)

        def safe(self):
            # other web pages must not be able to drive the simulation through the browser
            if self.headers.get("Host") not in allowed:
                self.reply(403, {"error": "wrong host"})
                return False
            origin = self.headers.get("Origin")
            if origin and origin.split("://")[-1] not in allowed:
                self.reply(403, {"error": "wrong origin"})
                return False
            return True

        def do_GET(self):
            if not self.safe():
                return
            url = urllib.parse.urlparse(self.path)
            q = dict(urllib.parse.parse_qsl(url.query))
            try:
                if url.path == "/api/ping":
                    return self.reply(200, {"app": "simulation-society", "rev": hub.rev, "world": hub.current, "twin": hub.current in hub.twins})
                if url.path == "/api/view":
                    w = hub.twins.get(hub.current) if q.get("twin") else hub.world
                    return self.reply(200, w.view(q["what"], q.get("arg", "")) if w else None)
                if url.path == "/api/buffer":
                    return self.reply(200, hub.world.buffer(q["what"]), "application/octet-stream")
                name = "index.html" if url.path == "/" else urllib.parse.unquote(url.path.lstrip("/"))
                file = (VIEWER / name).resolve()
                if VIEWER.resolve() not in file.parents or not file.is_file():
                    return self.reply(404, {"error": "not found"})
                kind = "application/wasm" if file.suffix == ".wasm" else mimetypes.guess_type(file.name)[0] or "application/octet-stream"
                self.reply(200, file.read_bytes(), kind)
            except (BrokenPipeError, ConnectionResetError):
                pass
            except Exception as e:
                self.reply(400, {"error": f"{type(e).__name__}: {e}"})

        def do_POST(self):
            if not self.safe():
                return
            try:
                if "application/json" not in (self.headers.get("Content-Type") or ""):
                    return self.reply(415, {"error": "send JSON"})
                n = int(self.headers.get("Content-Length") or 0)
                if n > 4_000_000:
                    return self.reply(413, {"error": "too large"})
                body = json.loads(self.rfile.read(n) or b"{}")
                if self.path != "/api/tool":
                    return self.reply(404, {"error": "not found"})
                self.reply(200, {"result": hub.call(body["name"], body.get("args"))})
            except (BrokenPipeError, ConnectionResetError):
                pass
            except (ValueError, KeyError, TypeError, IndexError, OSError) as e:
                self.reply(400, {"error": str(e)})
            except Exception as e:
                traceback.print_exc()
                self.reply(500, {"error": str(e)})

    return Handler


def start(hub, port=PORT):
    """Starts in the background. Returns the server; raises OSError if the port is taken."""
    server = ThreadingHTTPServer(("127.0.0.1", port), make_handler(hub, port))
    server.daemon_threads = True
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return server


class RemoteHub:
    """Same interface as Hub, for a world that another process is already serving."""

    def __init__(self, port=PORT):
        self.url = f"http://127.0.0.1:{port}"
        self._open = urllib.request.build_opener(urllib.request.ProxyHandler({})).open
        if json.load(self._open(self.url + "/api/ping", timeout=2)).get("app") != "simulation-society":
            raise OSError("another program uses this port")

    def call(self, name, args=None):
        req = urllib.request.Request(self.url + "/api/tool", json.dumps({"name": name, "args": args or {}}).encode(), {"Content-Type": "application/json"})
        try:
            return json.load(self._open(req, timeout=3600))["result"]
        except urllib.error.HTTPError as e:
            raise ValueError(json.load(e).get("error", str(e))) from None


def connect(port=PORT, **first):
    """Join the running server if there is one, otherwise start one. Returns (hub, joined)."""
    try:
        return RemoteHub(port), True
    except (OSError, ValueError):
        from .tools import Hub
        hub = Hub(**first)
        try:
            start(hub, port)
        except OSError:
            raise SystemExit(f"Port {port} is used by another program. Try --port {port + 1}") from None
        return hub, False
