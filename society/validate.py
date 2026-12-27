"""Checks the simulated society against published evidence and reports passes and misses alike.

kind:  emergent   no parameter sets this number; it comes out of the interactions
       calibrated a parameter was tuned so that this comes out right (a check on the tuning, not evidence)
       imposed    the study's number is itself a parameter (a check that the mechanism works as written)

The model was adjusted while these same tables were being watched, so none of this is a held-out test."""
import json
import math
import sys

from .core import World
from .experiment import run

mean = lambda v: sum(v) / len(v) if v else float("nan")


def _sd(v):
    m = mean(v)
    return math.sqrt(mean([(x - m) ** 2 for x in v]))


def _slope(x, y):
    mx, my = mean(x), mean(y)
    return sum((a - mx) * (b - my) for a, b in zip(x, y)) / max(1e-12, sum((a - mx) ** 2 for a in x))


def _ols(X, y):
    k = len(X[0])
    A = [[sum(r[i] * r[j] for r in X) for j in range(k)] + [sum(r[i] * v for r, v in zip(X, y))] for i in range(k)]
    for i in range(k):
        p = max(range(i, k), key=lambda r: abs(A[r][i]))
        A[i], A[p] = A[p], A[i]
        for r in range(k):
            if r != i and A[i][i]:
                f = A[r][i] / A[i][i]
                A[r] = [a - f * b for a, b in zip(A[r], A[i])]
    return [A[i][k] / A[i][i] for i in range(k)]


def stylised(reps=6, population=5000, years=30, profile="balanced"):
    from concurrent.futures import ThreadPoolExecutor
    import os
    def one(s):
        w = World(profile, population=population, seed=100 + s).step(years=years)
        return w.history(), w.distributions(), w.state()["balance_error"]
    with ThreadPoolExecutor(os.cpu_count() or 1) as ex:
        rs = list(ex.map(one, range(reps)))
    M = lambda k: mean([mean(h[k][24:]) for h, _, _ in rs])
    S = lambda k: mean([_sd(h[k][24::12]) for h, _, _ in rs])
    okun, zipf, mincer, gapm, gapf = [], [], [], [], []
    for h, d, _ in rs:
        g, u = h["growth"], h["unemployment"]
        t = range(36, len(g), 12)
        okun.append(_slope([g[i] for i in t], [u[i] - u[i - 12] for i in t]))
        f = [x for x in d["firm_sizes"] if x >= 5]
        zipf.append(len(f) / sum(math.log(x / 4.5) for x in f) if f else float("nan"))
        ws = [w for w in d["workers"] if w[2] > 0]
        mincer.append(_ols([[1, w[0], w[1], w[1] ** 2 / 100, w[3]] for w in ws], [math.log(w[2]) for w in ws])[1])
        le = d["life_expectancy_at_40_by_income"]
        gapm.append(le[4] - le[0]); gapf.append(le[9] - le[5])
    T = []
    add = lambda name, v, lo, hi, kind, src: T.append(dict(test=name, value=v, low=lo, high=hi, kind=kind, source=src, ok=bool(lo <= v <= hi)))
    add("Money accounting error / GDP", max(abs(r[2]) for r in rs), 0, 1e-9, "emergent", "Double-entry identity; must be zero up to rounding")
    add("Real GDP growth per year", mean([(h["gdp_per_capita"][-1] / h["gdp_per_capita"][0]) ** (1 / years) - 1 for h, _, _ in rs]), .008, .022, "calibrated", "Rich countries: about 1-2% per person")
    add("Volatility of yearly growth (sd)", S("growth"), .012, .035, "emergent", "OECD business cycles: roughly 2-3%")
    add("Unemployment, mean", M("unemployment"), .04, .09, "calibrated", "OECD long-run range")
    add("Unemployment, sd over time", S("unemployment"), .008, .03, "emergent", "OECD: roughly 1-3 points")
    add("Okun coefficient", mean(okun), -.75, -.2, "emergent", "Ball, Leigh & Loungani 2013: around -0.4 to -0.5, varying by country")
    add("Inflation, mean", M("inflation"), .01, .035, "calibrated", "2% target")
    add("Consumption share of GDP", M("consumption_share"), .5, .72, "emergent", "OECD national accounts")
    add("Investment share of GDP", M("investment_share"), .13, .25, "emergent", "OECD national accounts (business investment and housing)")
    add("Government revenue share of GDP", M("gov_revenue"), .28, .46, "emergent", "OECD")
    add("Disposable income Gini", M("gini_income"), .26, .38, "calibrated", "OECD range 0.24-0.40")
    add("Market income Gini", M("gini_market"), .42, .54, "emergent", "OECD range about 0.42-0.52")
    add("Wealth Gini", M("gini_wealth"), .6, .88, "emergent", "Household wealth surveys")
    add("Relative poverty (50% of median)", M("poverty"), .05, .17, "emergent", "OECD range 0.05-0.18")
    add("Firm size tail exponent", mean(zipf), .8, 1.35, "emergent", "Axtell 2001: about 1.06")
    add("Yearly firm failure rate", M("bankruptcies"), .05, .15, "emergent", "Business demography: about 8-12%")
    add("Mincer return to a school year", mean(mincer), .06, .13, "imposed", "Psacharopoulos & Patrinos 2018: 9%")
    add("Intergenerational earnings elasticity", M("mobility_ige"), .15, .55, "emergent", "Corak 2013: 0.15 (Denmark) to 0.5 (UK, US)")
    add("Life expectancy at birth", M("life_expectancy"), 76, 84, "calibrated", "Rich countries")
    add("Life expectancy gap, richest vs poorest 1%, men", mean(gapm), 11, 18, "calibrated", "Chetty et al. 2016: 14.6 years")
    add("Same gap, women", mean(gapf), 7, 13, "calibrated", "Chetty et al. 2016: 10.1 years")
    add("Total fertility rate", M("fertility"), 1.3, 2.1, "calibrated", "Rich countries")
    add("Life satisfaction (0-10)", M("happiness"), 5.8, 7.6, "calibrated", "World Happiness Report, rich countries")
    add("Prisoners per 100k", M("prison"), 50, 260, "emergent", "OECD median about 100-150")
    add("Turnout", M("turnout"), .5, .85, "calibrated", "National elections in the OECD")
    add("Home ownership", M("home_ownership"), .42, .8, "emergent", "OECD")
    return T


def causal(reps=16, population=5000, base=None, progress=None):
    """Replays well known natural and field experiments inside the simulation."""
    b = {"population": population, **(base or {})}
    T = []
    add = lambda name, v, ci, lo, hi, kind, src: T.append(dict(test=name, value=v, ci=ci, low=lo, high=hi, kind=kind, source=src, ok=bool(lo <= v <= hi)))
    say = progress or (lambda *_: None)

    def effect(arm, metrics, years, window, extra=None, control=None):
        return run({"base": b, "arms": {"control": control or {}, "x": arm}, "years": years, "window": window, "replicates": reps, "metrics": metrics, "series": True}, collect=extra)

    say("police and sentences")
    r = run({"base": b, "arms": {"control": {}, "police": {"set": {"police_spending": .012 * 1.4}}, "severity": {"set": {"sentence_severity": 2}}},
             "years": 6, "window": [2, 6], "replicates": reps, "metrics": ["crime"]})
    c = r["arms"]["control"]["crime"]["mean"]
    el = lambda x, k: math.log(max(1e-9, 1 + x / c)) / math.log(k)
    e = r["effects"]["police"]["crime"]
    add("Crime elasticity to police", el(e["mean"], 1.4), [el(e["low"], 1.4), el(e["high"], 1.4)], -.8, -.25, "imposed", "Chalfin & McCrary: about -0.5 (cost-weighted)")
    e = r["effects"]["severity"]["crime"]
    add("Crime elasticity to sentence length", el(e["mean"], 2), [el(e["low"], 2), el(e["high"], 2)], -.25, .05, "imposed", "Nagin 1998; Chalfin & McCrary 2017: small")

    say("cash transfers")
    r = effect({"events": [{"name": "cash_trial", "magnitude": .19}]}, ["employment"], 3, [1, 3], extra=lambda w: w.distributions().get("cash_trial"))
    p = [x["participation_effect"] for x in r["extra"]["x"] if x]
    from .experiment import summarise
    s = summarise(p)
    add("Participation effect of a $1,000/month trial", s["mean"], [s["low"], s["high"]], -.065, -.015, "calibrated", "Vivalt et al. 2024: -3.9 to -4.2 points")

    say("fiscal multipliers")
    off = {"fiscal_rule": 0}
    def multiplier(arm, years=3):
        r = run({"base": b, "arms": {"control": {"set": off}, "x": {**arm, "set": {**off, **arm.get("set", {})}}}, "years": years, "window": [0, years], "replicates": reps,
                 "metrics": ["gdp", "gov_spending", "gov_revenue", "debt"]}, collect=lambda w: None)
        return r
    r = multiplier({"set": {"infrastructure": .045}})
    e, c = r["effects"]["x"]["gdp"], r["arms"]["control"]["gdp"]["mean"]
    k = c * .015
    add("Multiplier of public investment", e["mean"] / k, [e["low"] / k, e["high"] / k], .5, 2.0, "emergent", "Gechert 2015: about 1.5; spending in general about 1")
    r = multiplier({"set": {"social_floor": .26, "child_benefit": .09}})
    d = r["effects"]["x"]["gov_spending"]["mean"]
    e = r["effects"]["x"]["gdp"]
    add("Multiplier of transfers", e["mean"] / (c * max(d, 1e-4)), [e["low"] / (c * max(d, 1e-4)), e["high"] / (c * max(d, 1e-4))], .1, 1.1, "emergent", "Gechert 2015: 0.3-0.4 below spending; mean estimate about 0.4-0.7")

    say("carbon price")
    r = effect({"set": {"carbon_tax": .25}}, ["emissions", "gdp"], 5, [2, 5])
    e = r["effects"]["x"]["emissions"]
    c = r["arms"]["control"]["emissions"]["mean"]
    add("Emissions after a carbon price (+25% on fossil energy)", e["mean"] / c, [e["low"] / c, e["high"] / c], -.21, -.04, "emergent", "Doebbeling-Hildebrandt et al. 2024: -4% to -21% in the first years")

    say("minimum wage")
    r = effect({"set": {"min_wage": .55}}, ["employment", "gini_income"], 5, [1, 5])
    e = r["effects"]["x"]["employment"]
    add("Employment effect of a 30% higher minimum wage", e["mean"], [e["low"], e["high"]], -.015, .01, "emergent", "Dube & Zipperer 2024: most studies find none or small job losses")

    say("pandemic")
    r = run({"base": b, "arms": {"control": {}, "free": {"events": ["pandemic"], "set": {"vaccination": 0}}, "lockdown": {"events": ["pandemic"], "set": {"vaccination": 0, "lockdown": .7}, "schedule": [{"year": 1, "set": {"lockdown": 0}}]}},
             "years": 1, "window": [.9, 1], "replicates": reps, "metrics": ["epidemic_deaths", "gdp"]})
    e = r["effects"]["free"]["epidemic_deaths"]
    add("Deaths per 1000 in an unmitigated COVID-like wave", e["mean"], [e["low"], e["high"]], 2.5, 12, "emergent", "Early 2020 projections for rich countries: about 5-8 per 1000")
    e2 = r["effects"]["lockdown"]["epidemic_deaths"]
    add("Same wave with a strict lockdown, share of deaths avoided", 1 - e2["mean"] / max(1e-9, e["mean"]), None, .3, 1, "emergent", "Direction and rough size only")

    say("country profiles")
    def prof(p, m):
        return mean([mean(World(p, population=population, seed=300 + s).step(years=20).history([m])[m][24:]) for s in range(max(2, reps // 4))])
    for m, hi_p, lo_p, src in [("gini_income", "liberal_market", "nordic", "Nordic countries are more equal"), ("trust", "nordic", "developing", "Trust is highest in Nordic countries"),
                               ("prison", "liberal_market", "nordic", "The US imprisons about 5-8 times more than Nordic countries"), ("mobility_ige", "liberal_market", "nordic", "Corak 2013: less mobility in the US than in Denmark")]:
        a_, b_ = prof(hi_p, m), prof(lo_p, m)
        add(f"{m}: {hi_p} / {lo_p}", a_ / b_, None, 1.08, 20, "emergent", src)
    return T


def show(rows):
    out = [f"{'':5}{'test':<58}{'model':>10}   {'evidence':<18}{'kind':<11}source"]
    for t in rows:
        ci = f" [{t['ci'][0]:.3g}, {t['ci'][1]:.3g}]" if t.get("ci") else ""
        out.append(f"{'ok' if t['ok'] else 'MISS':<5}{t['test']:<58}{t['value']:>10.3g}   {f'''{t['low']:g} to {t['high']:g}''':<18}{t['kind']:<11}{t['source']}{ci and '  95% CI' + ci}")
    n = sum(t["ok"] for t in rows)
    out.append(f"{n} of {len(rows)} inside the evidence range")
    return "\n".join(out)


def main(quick=False, out=None):
    a = stylised(3 if quick else 8)
    print(show(a), flush=True)
    b = causal(4 if quick else 24, progress=lambda s: print("  running:", s, file=sys.stderr, flush=True))
    print("\n" + show(b))
    if out:
        with open(out, "w", encoding="utf-8") as f:
            json.dump({"stylised": a, "causal": b}, f, indent=1)
    return a, b
