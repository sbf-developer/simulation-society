"""Controlled experiments. Every arm starts from an exact copy of the same society with the same luck, so the
difference between arms is the effect of the intervention plus the butterfly noise that replication averages out."""
import json
import math
import os
from concurrent.futures import ThreadPoolExecutor

from .core import METRICS, World

# two-sided 95% t quantiles
_T = {1: 12.71, 2: 4.30, 3: 3.18, 4: 2.78, 5: 2.57, 6: 2.45, 7: 2.36, 8: 2.31, 9: 2.26, 10: 2.23, 12: 2.18, 15: 2.13,
      20: 2.09, 25: 2.06, 30: 2.04, 40: 2.02, 60: 2.00}


def _t(df):
    return next((v for k, v in sorted(_T.items(), reverse=True) if df >= k), 12.71) if df < 120 else 1.96


def summarise(xs):
    n = len(xs)
    m = sum(xs) / n
    sd = math.sqrt(sum((x - m) ** 2 for x in xs) / (n - 1)) if n > 1 else 0.0
    half = _t(n - 1) * sd / math.sqrt(n) if n > 1 else float("nan")
    return {"mean": m, "sd": sd, "low": m - half, "high": m + half, "n": n}


def apply(world, arm):
    """arm = {"set": {lever: value}, "events": [{"name":..., "magnitude":..., "town":..., "year":...}],
    "schedule": [{"year": 2, "set": {...}}]}. Returns the timed steps that remain."""
    unknown = set(arm) - {"set", "events", "schedule", "name"}
    if unknown:
        raise ValueError(f"Unknown keys in arm: {', '.join(sorted(unknown))}")
    for k, v in (arm.get("set") or {}).items():
        world.set(k, v)
    timed = []
    for e in arm.get("events") or []:
        e = {"name": e} if isinstance(e, str) else e
        if e.get("year", 0) <= 0:
            world.event(e["name"], e.get("magnitude", 1), e.get("town"))
        else:
            timed.append((e["year"], "event", e))
    for s in arm.get("schedule") or []:
        timed.append((s["year"], "set", s["set"]))
    return sorted(timed, key=lambda x: x[0])


def _run_arm(world, arm, years):
    timed, now = apply(world, arm), 0.0
    for when, kind, what in timed:
        if when >= years:
            break
        world.step(months=round((when - now) * 12))
        now = when
        if kind == "event":
            world.event(what["name"], what.get("magnitude", 1), what.get("town"))
        else:
            for k, v in what.items():
                world.set(k, v)
    world.step(months=round((years - now) * 12))
    return world


def run(spec, progress=None, collect=None):
    """spec = {"base": {profile, population, ...}, "arms": {"name": arm, ...}, "years": 10, "replicates": 12,
    "metrics": [...], "window": [from_year, to_year]}. The first arm is the control."""
    unknown = set(spec) - {"base", "arms", "years", "replicates", "metrics", "window", "name", "first_seed", "series"}
    if unknown:
        raise ValueError(f"Unknown keys in experiment: {', '.join(sorted(unknown))}")
    arms = spec["arms"]
    if len(arms) < 1:
        raise ValueError("An experiment needs at least one arm")
    if "control" not in arms and len(arms) == 1:
        arms = {"control": {}, **arms}
    names, control = list(arms), "control" if "control" in arms else list(arms)[0]
    years, reps = float(spec.get("years", 10)), int(spec.get("replicates", 12))
    metrics = spec.get("metrics") or ["gdp_per_capita", "unemployment", "inflation", "gini_income", "poverty", "happiness",
                                      "life_expectancy", "crime", "approval", "debt", "emissions"]
    for m in metrics:
        if m not in METRICS:
            raise ValueError(f"Unknown metric {m!r}")
    lo, hi = spec.get("window") or (years / 2, years)
    a, b = int(lo * 12), max(int(lo * 12) + 1, int(hi * 12) + 1)
    base, seed0 = dict(spec.get("base") or {}), int(spec.get("first_seed", 1))

    def one(r):
        root = World(**{**base, "seed": seed0 + r})
        root.set("inflation_target", next(p["value"] for p in root.policies() if p["name"] == "inflation_target"))
        out = {}
        for n in names:
            w = _run_arm(root.clone(), arms[n], years)
            h = w.history(metrics)
            out[n] = {"mean": {m: sum(h[m][a:b]) / max(1, len(h[m][a:b])) for m in metrics}, "series": h,
                      "extra": collect(w) if collect else None}
        if progress:
            progress(r + 1, reps)
        return out

    with ThreadPoolExecutor(max(1, min(reps, os.cpu_count() or 1))) as ex:
        runs = list(ex.map(one, range(reps)))
    result = {"name": spec.get("name", ""), "control": control, "years": years, "replicates": reps, "window_years": [lo, hi],
              "arms": {}, "effects": {}}
    for n in names:
        result["arms"][n] = {m: summarise([r[n]["mean"][m] for r in runs]) for m in metrics}
        if n != control:
            result["effects"][n] = {}
            for m in metrics:
                s = summarise([r[n]["mean"][m] - r[control]["mean"][m] for r in runs])
                c = result["arms"][control][m]["mean"]
                s["percent"] = 100 * s["mean"] / abs(c) if c else None
                s["clear"] = bool(s["low"] > 0 or s["high"] < 0) if reps > 1 else None
                result["effects"][n][m] = s
    if spec.get("series"):
        result["series"] = {n: {m: [sum(r[n]["series"][m][t] for r in runs) / reps for t in range(len(runs[0][n]["series"][m]))]
                                for m in metrics} for n in names}
    if collect:
        result["extra"] = {n: [r[n]["extra"] for r in runs] for n in names}
    result["runs"] = [{n: r[n]["mean"] for n in names} for r in runs]
    return result


def table(result):
    """Plain text table of effects with 95% intervals."""
    lines = [f"{result['name'] or 'Experiment'}: {result['replicates']} paired replicates, averaged over years "
             f"{result['window_years'][0]:g} to {result['window_years'][1]:g}. Intervals are 95%."]
    for n, eff in result["effects"].items():
        lines += ["", f"{n} against {result['control']}", f"  {'metric':<20}{'control':>11}{'effect':>11}{'low':>11}{'high':>11}{'change':>9}"]
        for m, s in eff.items():
            c = result["arms"][result["control"]][m]["mean"]
            pct = f"{s['percent']:+.1f}%" if s["percent"] is not None else ""
            lines.append(f"  {m:<20}{c:>11.4g}{s['mean']:>+11.3g}{s['low']:>+11.3g}{s['high']:>+11.3g}{pct:>9}" + ("" if s["clear"] else "   not distinguishable from zero"))
    return "\n".join(lines)


def load(path):
    with open(path, encoding="utf-8") as f:
        return json.load(f)
