"""The harness: one set of tools, used by the MCP server, the HTTP API, the command line and the built-in agents."""
import json
import threading
from pathlib import Path

from . import experiment
from .core import ACTIONS, EVENTS, METRICS, PARAMS, POLICIES, PROFILES, World

GUIDE = """You are running a simulated society of several thousand individually simulated people, with households, firms, a bank,
a state, towns, crime, disease, politics, opinions and an environment. Nothing in it is real, and its results are hypotheses, not forecasts.

How to work:
1. overview shows where things stand. list_levers shows what you can change, with ranges and units.
2. Change things with set_policy, trigger_event or act_as_person, then advance time and look again. Many effects take years.
3. Do not judge a policy from one run. To learn what a policy causes, use run_experiment: it copies the same society,
   changes only what you say, repeats with different seeds and gives 95% intervals. Say so when an interval includes zero.
4. Use find_people and get_person to see who gains and who loses. Averages hide a lot.
5. branch_world makes a copy, so you can try something and still go back.
Report effects with their size and uncertainty, name the side effects, and say which mechanism in the model produced them."""


def _obj(props, required=()):
    return {"type": "object", "properties": props, "required": list(required), "additionalProperties": False}


S, N, I = {"type": "string"}, {"type": "number"}, {"type": "integer"}
LEVERS = {"type": "object", "additionalProperties": {"type": "number"}, "description": "lever or parameter name to new value"}
ARM = {"type": "object", "description": 'e.g. {"set": {"ubi": 0.2}, "events": [{"name": "pandemic", "magnitude": 1, "year": 2}], "schedule": [{"year": 3, "set": {"ubi": 0}}]}'}

TOOLS = [
    ("guide", "How this simulated society works and how to use it well. Read this first.", _obj({})),
    ("overview", "Current date, government, all metrics, towns and recent news of the current world.", _obj({})),
    ("list_levers", "Policy levers with value, range, unit and meaning. group is optional: Taxes, Welfare, Services, Law, Labour, Money, Environment, Health, Politics, Trade, Housing, Markets. Use group=parameters for behavioural assumptions and their sources.", _obj({"group": S})),
    ("list_metrics", "All metrics with units and meaning.", _obj({})),
    ("set_policy", "Change one or more policy levers or behavioural parameters. Values are clipped to their range.", _obj({"levers": LEVERS}, ["levers"])),
    ("release_policy", "Hand levers back to the elected government (when elected_rule is 1). Use * for all.", _obj({"name": S}, ["name"])),
    ("trigger_event", "Cause a shock: " + "; ".join(f"{k}: {v}" for k, v in EVENTS.items()), _obj({"name": {"type": "string", "enum": list(EVENTS)}, "magnitude": N, "town": S}, ["name"])),
    ("advance", "Let time pass, then report what changed. At most 100 years per call.", _obj({"years": N, "months": N, "days": I})),
    ("get_history", "Monthly time series. every=12 gives one value per year.", _obj({"metrics": {"type": "array", "items": S}, "every": I}, ["metrics"])),
    ("get_news", "What happened since a given day.", _obj({"since_day": I})),
    ("get_distributions", "Income, wealth, wage and happiness distributions, age pyramid, opinion map, jobs, firm sizes, state budget, cash trial results.", _obj({})),
    ("find_people", "Find up to 25 people. Filters joined by &: age, health, happiness, stress, education, income_rank, wealth, opinion_economic, opinion_social, convictions, trust, protest, homeless, immigrant with < > =, and status, town, party, name, sex, sector with =. Example: age>60&status=retired&income_rank<0.2", _obj({"query": S})),
    ("get_person", "One person's traits, health, work, household, relations, worries and life story.", _obj({"id": I}, ["id"])),
    ("get_firm", "One firm's books and staff.", _obj({"id": I}, ["id"])),
    ("act_as_person", "Make one person do something: " + "; ".join(f"{k}: {v}" for k, v in ACTIONS.items()), _obj({"id": I, "action": {"type": "string", "enum": list(ACTIONS)}, "arg": S}, ["id", "action"])),
    ("new_world", "Create a world and switch to it. profile: " + "; ".join(f"{k}: {v}" for k, v in PROFILES.items()) + ". settings may hold any lever, plus towns, minority_share, development, resources, inequality.", _obj({"name": S, "profile": {"type": "string", "enum": list(PROFILES)}, "population": I, "seed": I, "settings": LEVERS}, ["name"])),
    ("branch_world", "Copy the current world under a new name and switch to the copy.", _obj({"name": S}, ["name"])),
    ("switch_world", "Make another world the current one.", _obj({"name": S}, ["name"])),
    ("list_worlds", "All worlds with date and key metrics.", _obj({})),
    ("compare_worlds", "Put the metrics of two worlds side by side.", _obj({"a": S, "b": S}, ["a", "b"])),
    ("start_comparison", "Copy the current world as an untouched twin that moves forward in step with it, so that later changes can be compared with what would have happened anyway. One pair is one run: use run_experiment for evidence.", _obj({})),
    ("get_comparison", "Metrics of the current world beside its untouched twin.", _obj({})),
    ("stop_comparison", "Drop the twin.", _obj({})),
    ("run_experiment", "Controlled experiment on fresh societies with paired seeds. Gives effects with 95% intervals. The current world is not touched.",
     _obj({"arms": {"type": "object", "additionalProperties": ARM, "description": "arm name to arm; the control arm is added if you leave it out"}, "years": N, "replicates": I, "metrics": {"type": "array", "items": S},
           "window": {"type": "array", "items": N, "description": "years to average over, default the second half"}, "profile": {"type": "string", "enum": list(PROFILES)}, "population": I, "settings": LEVERS}, ["arms"])),
    ("save_world", "Save the current world as a recipe file that rebuilds it exactly.", _obj({"file": S}, ["file"])),
    ("load_world", "Rebuild a world from a recipe file.", _obj({"file": S, "name": S}, ["file", "name"])),
]


def _r(v):
    return float(f"{v:.4g}") if isinstance(v, float) else v


class Hub:
    """Holds the worlds that the viewer, people and agents share."""

    MAX_WORLDS = 12

    def __init__(self, folder="results", **first):
        self.lock = threading.RLock()
        self.worlds, self.current, self.rev = {}, "main", 0
        self.folder = Path(folder)
        self.twins = {}
        self.worlds["main"] = World(**first)

    @property
    def world(self):
        return self.worlds[self.current]

    def call(self, name, args=None):
        args = args or {}
        spec = next((t for t in TOOLS if t[0] == name), None)
        if not spec:
            raise ValueError(f"Unknown tool {name!r}")
        schema = spec[2]
        extra = set(args) - set(schema["properties"])
        if extra:
            raise ValueError(f"{name} does not take {', '.join(sorted(extra))}")
        missing = [r for r in schema["required"] if r not in args]
        if missing:
            raise ValueError(f"{name} needs {', '.join(missing)}")
        fn = getattr(self, "t_" + name)
        if name == "run_experiment":  # long, and works on its own worlds
            return fn(**args)
        with self.lock:
            return fn(**args)

    # ---- reading
    def t_guide(self):
        return GUIDE

    def t_overview(self):
        w = self.world
        s = w.state()
        s["metrics"] = {k: _r(v) for k, v in s["metrics"].items()}
        s["towns"] = [{k: _r(t[k]) for k in ("name", "population", "unemployment", "house_price_index", "pollution")} for t in s["towns"]]
        s["world"] = self.current
        s["recent_news"] = [n["date"] + ": " + n["text"] for n in w.news(s["day"] - 720)[-12:]]
        return s

    def t_list_levers(self, group=None):
        if group and group.lower() == "parameters":
            return [{k: x[k] for k in ("name", "value", "min", "max", "kind", "source")} for x in self.world.params()]
        rows = [{k: x[k] for k in ("name", "group", "value", "min", "max", "unit", "desc")} for x in self.world.policies() if not group or x["group"].lower() == group.lower()]
        if not rows:
            raise ValueError("Unknown group. Use one of: " + ", ".join(sorted({p["group"] for p in POLICIES.values()})) + ", parameters")
        return rows

    def t_list_metrics(self):
        return list(METRICS.values())

    def t_get_history(self, metrics, every=1):
        for m in metrics:
            if m not in METRICS:
                raise ValueError(f"Unknown metric {m!r}")
        return {"every_months": max(1, int(every)), "series": {k: [_r(x) for x in v] for k, v in self.world.history(metrics, max(1, int(every))).items()}}

    def t_get_news(self, since_day=None):
        return self.world.news(since_day)[-200:]

    def t_get_distributions(self):
        d = self.world.distributions()
        d.pop("workers", None)
        d["firm_sizes"] = d["firm_sizes"][:40]
        return d

    def t_find_people(self, query=""):
        return self.world.find(query)

    def t_get_person(self, id):
        return self.world.person(id)

    def t_get_firm(self, id):
        return self.world.firm(id)

    # ---- acting
    def t_set_policy(self, levers):
        bad = [k for k in levers if k not in POLICIES and k not in PARAMS]
        if bad:
            raise ValueError(f"Unknown lever: {', '.join(bad)}. Use list_levers to see the names")
        for k, v in levers.items():
            self.world.set(k, v)
        self.rev += 1
        now = {x["name"]: x["value"] for x in self.world.policies() + self.world.params()}
        return {k: _r(now[k]) for k in levers}

    def t_release_policy(self, name):
        self.world.unlock(name)
        return "ok"

    def t_trigger_event(self, name, magnitude=1.0, town=None):
        self.world.event(name, magnitude, town)
        self.rev += 1
        return self.world.news()[-1]["text"]

    def t_advance(self, years=0, months=0, days=0):
        total = 360 * years + 30 * months + days
        if not 0 < total <= 36000:
            raise ValueError("Advance between 1 day and 100 years")
        w = self.world
        a, day = w.metrics(), w.state()["day"]
        w.step(days=total)
        if self.current in self.twins:
            self.twins[self.current].step(days=total)
        self.rev += 1
        s = w.state()
        b = s["metrics"]
        change = {k: {"from": _r(a[k]), "to": _r(b[k])} for k in b if abs(b[k] - a[k]) > 1e-9 and abs(b[k] - a[k]) > .02 * max(abs(a[k]), 1e-6)}
        return {"date": s["date"], "government": s["government"], "changed_metrics": change, "news": [n["date"] + ": " + n["text"] for n in w.news(day)][-25:]}

    def t_act_as_person(self, id, action, arg=""):
        r = self.world.act(id, action, arg)
        self.rev += 1
        return {"result": r, "person": self.world.person(id) if r != "no such living person" else None}

    def t_start_comparison(self):
        self.twins[self.current] = self.world.clone()
        self.rev += 1
        return "An untouched twin now moves in step with this world"

    def t_get_comparison(self):
        if self.current not in self.twins:
            raise ValueError("Start one first with start_comparison")
        x, y = self.world.metrics(), self.twins[self.current].metrics()
        return {k: {"this_world": _r(x[k]), "untouched_twin": _r(y[k])} for k in x}

    def t_stop_comparison(self):
        self.twins.pop(self.current, None)
        self.rev += 1
        return "ok"

    # ---- worlds
    def _room(self, name):
        if not name or len(name) > 60:
            raise ValueError("Give the world a short name")
        if name not in self.worlds and len(self.worlds) >= self.MAX_WORLDS:
            old = next(k for k in self.worlds if k not in ("main", self.current))
            del self.worlds[old]
            self.twins.pop(old, None)
        self.twins.pop(name, None)

    def t_new_world(self, name, profile="balanced", population=5000, seed=1, settings=None):
        if not 300 <= int(population) <= 100000:
            raise ValueError("population must be between 300 and 100000")
        self._room(name)
        self.worlds[name] = World(profile, population, seed, **(settings or {}))
        self.current = name
        self.rev += 1
        return self.t_overview()

    def t_branch_world(self, name):
        self._room(name)
        self.worlds[name] = self.world.clone()
        self.current = name
        self.rev += 1
        return f"Now in {name}, an exact copy"

    def t_switch_world(self, name):
        if name not in self.worlds:
            raise ValueError(f"No world called {name!r}. There are: {', '.join(self.worlds)}")
        self.current = name
        self.rev += 1
        return self.t_overview()

    def t_list_worlds(self):
        out = []
        for k, w in self.worlds.items():
            s = w.state()
            out.append({"name": k, "current": k == self.current, "date": s["date"], "profile": s["profile"], **{m: _r(s["metrics"][m]) for m in ("population", "gdp_per_capita", "unemployment", "gini_income", "happiness")}})
        return out

    def t_compare_worlds(self, a, b):
        for n in (a, b):
            if n not in self.worlds:
                raise ValueError(f"No world called {n!r}")
        x, y = self.worlds[a].metrics(), self.worlds[b].metrics()
        return {k: {a: _r(x[k]), b: _r(y[k])} for k in x}

    def t_run_experiment(self, arms, years=8, replicates=8, metrics=None, window=None, profile="balanced", population=4000, settings=None):
        if not 1 <= int(replicates) <= 200 or not 0 < years <= 100:
            raise ValueError("replicates must be 1 to 200, years up to 100")
        r = experiment.run({"base": {"profile": profile, "population": population, **(settings or {})}, "arms": arms, "years": years, "replicates": int(replicates), "metrics": metrics, "window": window})
        return {"replicates": r["replicates"], "window_years": r["window_years"], "table": experiment.table(r)}

    def _file(self, file):
        name = Path(file).name
        if not name or name.startswith("."):
            raise ValueError("Give a file name")
        return self.folder / (name if name.endswith(".json") else name + ".json")

    def t_save_world(self, file):
        self.folder.mkdir(parents=True, exist_ok=True)
        p = self._file(file)
        p.write_text(json.dumps(self.world.recipe()), encoding="utf-8")
        return f"Saved to {p}"

    def t_load_world(self, file, name):
        self._room(name)
        self.worlds[name] = World.rebuild(json.loads(self._file(file).read_text(encoding="utf-8")))
        self.current = name
        self.rev += 1
        return self.t_overview()
