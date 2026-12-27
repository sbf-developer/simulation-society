"""Run with: python -m unittest discover tests"""
import http.server
import json
import math
import os
import subprocess
import sys
import threading
import unittest
import urllib.error
import urllib.request
from pathlib import Path

ROOT = Path(__file__).parent.parent
sys.path.insert(0, str(ROOT))
from society import EVENTS, METRICS, POLICIES, PROFILES, World, agent, experiment, server  # noqa: E402
from society.tools import TOOLS, Hub  # noqa: E402

SMALL = dict(population=1200, burn_in=3)


class Engine(unittest.TestCase):
    def test_money_balances_in_every_profile_through_every_shock(self):
        for p in PROFILES:
            w = World(p, seed=3, **SMALL)
            for e in EVENTS:
                w.event(e, 1.5)
                w.step(months=5)
            self.assertLess(abs(w.state()["balance_error"]), 1e-9, p)
            self.assertTrue(all(math.isfinite(v) for v in w.metrics().values()), p)
            self.assertGreater(w.metrics()["population"], 300, p)

    def test_extreme_levers_do_not_break_the_world(self):
        for end in ("min", "max"):
            for name, spec in POLICIES.items():
                w = World(seed=2, population=600, burn_in=1).set(name, spec[end]).step(years=4)
                self.assertTrue(all(math.isfinite(v) for v in w.metrics().values()), (name, end))
                self.assertLess(abs(w.state()["balance_error"]), 1e-8, (name, end))

    def test_same_seed_same_history_and_other_seed_other_history(self):
        a, b, c = (World(seed=s, **SMALL).step(years=5).history(["gdp"])["gdp"] for s in (5, 5, 6))
        self.assertEqual(a, b)
        self.assertNotEqual(a, c)

    def test_clone_is_exact_and_independent(self):
        w = World(seed=5, **SMALL).step(years=2)
        c = w.clone()
        self.assertEqual(w.step(years=3).metrics(), c.step(years=3).metrics())
        c.set("ubi", .5)
        c.step(years=1)
        w.step(years=1)
        self.assertNotEqual(w.metrics(), c.metrics())

    def test_recipe_rebuilds_the_world(self):
        w = World("nordic", seed=8, **SMALL).step(years=1)
        w.set("carbon_tax", 1).event("flood", 1)
        w.act(w.find("age>25&status=employed")[0]["id"], "quit")
        w.step(years=2)
        self.assertEqual(World.rebuild(json.loads(json.dumps(w.recipe()))).metrics(), w.metrics())

    def test_bad_input_is_refused(self):
        w = World(seed=1, **SMALL)
        self.assertRaises(ValueError, w.set, "nonsense", 1)
        self.assertRaises(ValueError, w.set, "ubi", float("nan"))
        self.assertRaises(ValueError, w.event, "nonsense")
        self.assertRaises(ValueError, w.find, "nonsense>1")
        self.assertRaises(ValueError, World, "atlantis")
        self.assertIn("error", w.person(10 ** 8))


class Experiments(unittest.TestCase):
    def test_no_treatment_no_effect(self):
        r = experiment.run({"base": SMALL, "arms": {"control": {}, "same": {}}, "years": 2, "replicates": 3})
        self.assertTrue(all(abs(e["mean"]) < 1e-12 for e in r["effects"]["same"].values()))

    def test_schedule_and_events(self):
        r = experiment.run({"base": SMALL, "arms": {"x": {"events": [{"name": "drought", "year": .5}], "schedule": [{"year": 1, "set": {"ubi": .3}}]}}, "years": 2, "replicates": 2, "metrics": ["gini_income"]})
        self.assertIn("x against control", experiment.table(r))
        self.assertRaises(ValueError, experiment.run, {"arms": {"x": {"typo": 1}}, "base": SMALL, "replicates": 1})


class Harness(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.hub = Hub(folder="/tmp/society-test", **SMALL)
        cls.port = 8791
        cls.srv = server.start(cls.hub, cls.port)

    def test_every_tool_exists_and_the_reading_ones_answer(self):
        for name, _, schema in TOOLS:
            self.assertTrue(hasattr(self.hub, "t_" + name), name)
            if not schema["required"] and name not in ("advance", "stop_comparison", "start_comparison", "get_comparison"):
                json.dumps(self.hub.call(name))

    def test_twin_branch_save(self):
        h = server.RemoteHub(self.port)
        h.call("start_comparison")
        h.call("set_policy", {"levers": {"vat": .4}})
        h.call("advance", {"months": 14})
        self.assertNotEqual(*h.call("get_comparison")["gini_income"].values())
        h.call("branch_world", {"name": "b"})
        h.call("save_world", {"file": "../../x"})
        self.assertTrue(Path("/tmp/society-test/x.json").exists())
        h.call("load_world", {"file": "x", "name": "c"})
        h.call("switch_world", {"name": "main"})
        self.assertRaises(ValueError, h.call, "set_policy", {"levers": {"bogus": 1}})

    def test_other_sites_cannot_drive_it(self):
        url = f"http://127.0.0.1:{self.port}/api/tool"
        for head in ({"Host": "evil.example"}, {"Origin": "https://evil.example"}, {"Content-Type": "text/plain"}):
            req = urllib.request.Request(url, b'{"name":"guide"}', {"Content-Type": "application/json", **head})
            with self.assertRaises(urllib.error.HTTPError):
                urllib.request.urlopen(req)
        with self.assertRaises(urllib.error.HTTPError):
            urllib.request.urlopen(f"http://127.0.0.1:{self.port}/%2e%2e/build.py")

    def test_mcp(self):
        ask = [{"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {}}, {"jsonrpc": "2.0", "method": "notifications/initialized"}, {"jsonrpc": "2.0", "id": 2, "method": "tools/list"},
               {"jsonrpc": "2.0", "id": 3, "method": "tools/call", "params": {"name": "overview", "arguments": {}}}, {"jsonrpc": "2.0", "id": 4, "method": "nope"}]
        r = subprocess.run([sys.executable, "-m", "society", "mcp", "--port", "8792", "--population", "600"], input="\n".join(map(json.dumps, ask)) + "\n", capture_output=True, text=True, cwd=ROOT, timeout=120)
        out = [json.loads(x) for x in r.stdout.splitlines()]
        self.assertEqual([x["id"] for x in out], [1, 2, 3, 4])
        self.assertEqual(len(out[1]["result"]["tools"]), len(TOOLS))
        self.assertFalse(out[2]["result"]["isError"])
        self.assertIn("error", out[3])

    def test_api_agents_in_both_dialects(self):
        class Fake(http.server.BaseHTTPRequestHandler):
            step = 0
            def log_message(self, *a): pass
            def do_POST(self):
                body = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
                Fake.step += 1
                tool, tools = Fake.step % 2 == 1, "tools" in body
                if self.path.endswith("/messages"):
                    c = [{"type": "tool_use", "id": "a", "name": "set_policy", "input": {"levers": {"ubi": .1}}}] if tools and tool else [{"type": "text", "text": '{"thought":"fine","action":"save","arg":"1"}'}]
                    r = {"content": c, "usage": {"input_tokens": 1, "output_tokens": 1}}
                else:
                    m = {"role": "assistant", "content": None, "tool_calls": [{"id": "a", "type": "function", "function": {"name": "advance", "arguments": '{"months":1}'}}]} if tools and tool else {"role": "assistant", "content": "Report"}
                    r = {"choices": [{"message": m}], "usage": {"total_tokens": 2}}
                d = json.dumps(r).encode()
                self.send_response(200); self.send_header("Content-Length", str(len(d))); self.end_headers(); self.wfile.write(d)
        s = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Fake)
        threading.Thread(target=s.serve_forever, daemon=True).start()
        url = f"http://127.0.0.1:{s.server_port}"
        os.environ["NO_PROXY"] = os.environ["no_proxy"] = "127.0.0.1"
        os.environ["ANTHROPIC_API_KEY"] = os.environ["DEEPSEEK_API_KEY"] = "test"
        for provider in ("anthropic", "deepseek"):
            Fake.step, said = 0, []
            agent.govern(self.hub, agent.Model(provider, "m", url), "help the poor", 4, said.append)
            self.assertTrue(any("  > " in x for x in said))
        log = agent.inhabit(self.hub, agent.Model("anthropic", "m", url), people=2, months=3, every=3, say=lambda *_: None)
        self.assertEqual([x["result"] for x in log], ["ok", "ok"])


if __name__ == "__main__":
    unittest.main()
