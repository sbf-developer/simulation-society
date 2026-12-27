"""Thin ctypes binding around the C++ engine. Standard library only."""
import ctypes as C
import json
import os
import platform
import threading
from pathlib import Path

PROFILES = {
    "balanced": "A middle-of-the-road rich country with a mixed economy",
    "nordic": "High taxes, strong welfare state, high trust, low corruption",
    "liberal_market": "Low taxes, thin safety net, weak unions, long sentences, costly tertiary education",
    "developing": "Low income, young population, weak state capacity, fast catch-up growth",
    "petrostate": "Resource wealth, almost no income tax, limited democracy",
    "autocracy": "No free elections, controlled press, strong police",
    "green_commons": "Wealth tax, carbon tax, public housing, small basic income, protected land",
}
EVENTS = {
    "pandemic": "A new virus. magnitude 1 = COVID-like severity",
    "drought": "Failed rains cut harvests",
    "flood": "Flood damage in one town",
    "storm": "Storm damage in one town",
    "earthquake": "Heavy damage and deaths in one town",
    "wildfire": "Forest fires",
    "financial_crisis": "Loan losses, falling house prices, collapsing confidence",
    "energy_shock": "World energy prices jump (magnitude 1 = +150%) and slowly return",
    "trade_blockade": "Trade is cut off, then slowly recovers",
    "refugee_wave": "Refugees equal to 2% of the population x magnitude",
    "ai_breakthrough": "Automation raises productivity unevenly and disrupts jobs",
    "resource_discovery": "New fossil and ore deposits",
    "scandal": "Corruption scandal hits trust and approval",
    "money_drop": "One-off cash payment to every household, magnitude x half an average wage per adult equivalent",
    "early_election": "Elections are held now",
    "cash_trial": "Randomised trial: a third of lower-income people aged 21-40 get magnitude x average wage per month for 3 years",
}
ACTIONS = {
    "quit": "Quit the current job", "seek_job": "Apply for a job (arg: sector, optional)", "move": "Move town (arg: town name)",
    "found_firm": "Start a firm (arg: sector)", "save": "Save more or less (arg: -2..2)", "study": "Go back to school",
    "befriend": "Make a friend (arg: person id)", "opinion_economic": "Set economic opinion (arg: -1 left .. 1 right)",
    "opinion_social": "Set social opinion (arg: -1 liberal .. 1 conservative)", "vote": "Commit to a party (arg: party name)",
    "protest": "Join a protest", "donate": "Give to someone poor (arg: x average monthly wage)", "separate": "Leave the partner",
    "have_child": "Have a child", "commit_theft": "Commit a theft",
}


def _library_path():
    env = os.environ.get("SOCIETY_LIB")
    if env:
        return env
    machine = platform.machine().lower()
    arch = "arm64" if machine in ("arm64", "aarch64") else "x64"
    name = {"Windows": f"society-windows-{arch}.dll", "Darwin": f"society-macos-{arch}.dylib"}.get(
        platform.system(), f"society-linux-{arch}.so")
    path = Path(__file__).parent / "lib" / name
    if not path.exists():
        raise RuntimeError(f"No prebuilt engine for this computer ({name}). Run: python build.py")
    return str(path)


_lib = C.CDLL(_library_path())
_lib.soc_new.restype = _lib.soc_clone.restype = C.c_void_p
_lib.soc_new.argtypes = [C.c_char_p, C.c_int]
_lib.soc_clone.argtypes = _lib.soc_free.argtypes = [C.c_void_p]
_lib.soc_step.argtypes = [C.c_void_p, C.c_int]
_lib.soc_set.argtypes = [C.c_void_p, C.c_char_p, C.c_double]
_lib.soc_unlock.argtypes = [C.c_void_p, C.c_char_p]
_lib.soc_event.argtypes = [C.c_void_p, C.c_char_p, C.c_double, C.c_int]
_lib.soc_act.argtypes = [C.c_void_p, C.c_int, C.c_char_p, C.c_char_p]
_lib.soc_act.restype = _lib.soc_json.restype = C.c_char_p
_lib.soc_json.argtypes = [C.c_void_p, C.c_char_p, C.c_char_p]
_lib.soc_reseed.argtypes = [C.c_void_p, C.c_double]
_lib.soc_buffer.argtypes = [C.c_void_p, C.c_char_p, C.POINTER(C.c_int)]
_lib.soc_buffer.restype = C.POINTER(C.c_float)


class World:
    """One society. Methods are thread safe; different worlds can run in parallel threads."""

    def __init__(self, profile="balanced", population=5000, seed=1, burn_in=12, _ptr=None, **settings):
        self.lock = threading.RLock()
        if _ptr is not None:
            self._p, self.config, self.log = _ptr, settings["config"], settings["log"]
            return
        self.log = []
        if profile not in PROFILES:
            raise ValueError(f"Unknown profile {profile!r}. Choose from {', '.join(PROFILES)}")
        known = {"towns", "minority_share", "development", "resources", "inequality"}
        for k in settings:
            if k not in known and k not in _NAMES:
                raise ValueError(f"Unknown setting {k!r}")
        cfg = {"profile": profile, "population": int(population), "seed": int(seed), **settings}
        self.config = {**cfg, "burn_in": burn_in}
        text = ";".join(f"{k}={v}" for k, v in cfg.items())
        self._p = _lib.soc_new(text.encode(), int(burn_in))

    def clone(self):
        """An exact copy that can be steered separately: the basis of counterfactual experiments."""
        with self.lock:
            return World(_ptr=_lib.soc_clone(self._p), config=dict(self.config), log=[dict(x) for x in self.log])

    def __del__(self):
        if getattr(self, "_p", None):
            _lib.soc_free(self._p)
            self._p = None

    def step(self, days=0, months=0, years=0):
        with self.lock:
            n = int(round(days + 30 * months + 360 * years))
            _lib.soc_step(self._p, n)
            if self.log and "step" in self.log[-1]:
                self.log[-1]["step"] += n
            else:
                self.log.append({"step": n})
        return self

    def set(self, name, value):
        """Set a policy lever or a behavioural parameter by name."""
        with self.lock:
            if not _lib.soc_set(self._p, name.encode(), float(value)):
                raise ValueError(f"Unknown lever or parameter {name!r}, or not a number")
            self.log.append({"set": name, "value": float(value)})
        return self

    def unlock(self, name="*"):
        """Hand a lever back to the elected government (only matters when elected_rule is 1)."""
        with self.lock:
            _lib.soc_unlock(self._p, name.encode())
            self.log.append({"unlock": name})

    def event(self, name, magnitude=1.0, town=None):
        with self.lock:
            t = -1
            if town is not None:
                names = [x["name"] for x in self.state()["towns"]]
                t = names.index(town) if town in names else int(town)
            if not _lib.soc_event(self._p, name.encode(), float(magnitude), t):
                raise ValueError(f"Unknown event {name!r}. Choose from {', '.join(EVENTS)}")
            self.log.append({"event": name, "magnitude": float(magnitude), "town": town})
        return self

    def act(self, person, action, arg=""):
        with self.lock:
            self.log.append({"act": action, "person": int(person), "arg": str(arg)})
            return _lib.soc_act(self._p, int(person), action.encode(), str(arg).encode()).decode()

    def view(self, what, arg=""):
        with self.lock:
            return json.loads(_lib.soc_json(self._p, what.encode(), str(arg).encode()).decode("utf-8", "replace"))

    def state(self): return self.view("state")
    def metrics(self): return self.state()["metrics"]
    def policies(self): return self.view("policies")
    def params(self): return self.view("params")
    def person(self, i): return self.view("person", i)
    def firm(self, i): return self.view("firm", i)
    def building(self, i): return self.view("building", i)
    def distributions(self): return self.view("distributions")

    def news(self, since_day=None): return self.view("news", "" if since_day is None else since_day)

    def find(self, query=""):
        """Find people, e.g. 'age>30&status=unemployed&town=Aldermoor'."""
        r = self.view("find", query)
        if isinstance(r, dict):
            raise ValueError(r["error"])
        return r

    def history(self, names=(), every=1):
        return self.view("history", ",".join(names) + f";{every}")["series"]

    def reseed(self, seed):
        """Keep the world as it is but change its future luck."""
        with self.lock:
            _lib.soc_reseed(self._p, float(seed))
            self.log.append({"reseed": seed})
        return self

    def recipe(self):
        """Everything needed to rebuild this exact world on the same engine build: its settings and what was done to it."""
        return {"config": self.config, "log": self.log}

    @staticmethod
    def rebuild(recipe):
        w = World(**recipe["config"])
        for x in recipe["log"]:
            if "step" in x:
                w.step(days=x["step"])
            elif "set" in x:
                w.set(x["set"], x["value"])
            elif "event" in x:
                w.event(x["event"], x["magnitude"], x["town"])
            elif "act" in x:
                w.act(x["person"], x["act"], x["arg"])
            elif "unlock" in x:
                w.unlock(x["unlock"])
            elif "reseed" in x:
                w.reseed(x["reseed"])
        return w

    def buffer(self, what):
        with self.lock:
            n = C.c_int()
            p = _lib.soc_buffer(self._p, what.encode(), C.byref(n))
            return C.string_at(p, n.value * 4) if n.value else b""


_NAMES = set()
_probe = World("balanced", population=300, burn_in=0)
POLICIES = {p["name"]: p for p in _probe.policies()}
PARAMS = {p["name"]: p for p in _probe.params()}
METRICS = {m["name"]: m for m in _probe.view("metrics")}
_NAMES.update(POLICIES, PARAMS)
del _probe
