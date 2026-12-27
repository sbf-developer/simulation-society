# How well does it match the real world?

37 of 39 comparisons fall inside the evidence range. Rerun them with `python -m society validate` (about 5 minutes).

Read this with care:

- **None of this is a held-out test.** The model was adjusted while these tables were being watched.
- *imposed* rows only show that a mechanism works as written. *calibrated* rows show that tuning worked. *emergent* rows are the interesting ones: no parameter sets them, though the tuning may have nudged them.
- The evidence ranges are deliberately broad summaries, set by hand from the named sources. The last four rows only test the direction of a difference between country types.
- Several cited figures come from the abstracts and summaries of the studies, and some textbook ranges (OECD shares, firm failure rates, COVID projections) were not looked up again for this project. Check a source before you lean on it.
- These checks cover the first 30 years. Over centuries, small yearly growth and inflation compound into huge sums, and booms and busts can get deeper than anything checked here. Treat runs beyond about 50 years as play.
- The two misses: unemployment reacts too strongly to the business cycle. Firms here adjust staff faster than real firms, which mostly cut hours first.

## Levels and patterns (balanced country, 5,000 people, 8 worlds, 30 years)

| | Test | Model | 95% interval | Evidence range | Kind | Source |
|---|---|---|---|---|---|---|
| in | Money accounting error / GDP | 2.74e-13 |  | 0 to 1e-09 | emergent | Double-entry identity; must be zero up to rounding |
| in | Real GDP growth per year | 0.0147 |  | 0.008 to 0.022 | calibrated | Rich countries: about 1-2% per person |
| in | Volatility of yearly growth (sd) | 0.0276 |  | 0.012 to 0.035 | emergent | OECD business cycles: roughly 2-3% |
| in | Unemployment, mean | 0.055 |  | 0.04 to 0.09 | calibrated | OECD long-run range |
| **out** | Unemployment, sd over time | 0.031 |  | 0.008 to 0.03 | emergent | OECD: roughly 1-3 points |
| **out** | Okun coefficient | -0.758 |  | -0.75 to -0.2 | emergent | Ball, Leigh & Loungani 2013: around -0.4 to -0.5, varying by country |
| in | Inflation, mean | 0.0314 |  | 0.01 to 0.035 | calibrated | 2% target |
| in | Consumption share of GDP | 0.628 |  | 0.5 to 0.72 | emergent | OECD national accounts |
| in | Investment share of GDP | 0.179 |  | 0.13 to 0.25 | emergent | OECD national accounts (business investment and housing) |
| in | Government revenue share of GDP | 0.326 |  | 0.28 to 0.46 | emergent | OECD |
| in | Disposable income Gini | 0.315 |  | 0.26 to 0.38 | calibrated | OECD range 0.24-0.40 |
| in | Market income Gini | 0.436 |  | 0.42 to 0.54 | emergent | OECD range about 0.42-0.52 |
| in | Wealth Gini | 0.654 |  | 0.6 to 0.88 | emergent | Household wealth surveys |
| in | Relative poverty (50% of median) | 0.121 |  | 0.05 to 0.17 | emergent | OECD range 0.05-0.18 |
| in | Firm size tail exponent | 0.853 |  | 0.8 to 1.35 | emergent | Axtell 2001: about 1.06 |
| in | Yearly firm failure rate | 0.116 |  | 0.05 to 0.15 | emergent | Business demography: about 8-12% |
| in | Mincer return to a school year | 0.1 |  | 0.06 to 0.13 | imposed | Psacharopoulos & Patrinos 2018: 9% |
| in | Intergenerational earnings elasticity | 0.378 |  | 0.15 to 0.55 | emergent | Corak 2013: 0.15 (Denmark) to 0.5 (UK, US) |
| in | Life expectancy at birth | 77.9 |  | 76 to 84 | calibrated | Rich countries |
| in | Life expectancy gap, richest vs poorest 1%, men | 14.5 |  | 11 to 18 | calibrated | Chetty et al. 2016: 14.6 years |
| in | Same gap, women | 10 |  | 7 to 13 | calibrated | Chetty et al. 2016: 10.1 years |
| in | Total fertility rate | 2.03 |  | 1.3 to 2.1 | calibrated | Rich countries |
| in | Life satisfaction (0-10) | 6.76 |  | 5.8 to 7.6 | calibrated | World Happiness Report, rich countries |
| in | Prisoners per 100k | 155 |  | 50 to 260 | emergent | OECD median about 100-150 |
| in | Turnout | 0.706 |  | 0.5 to 0.85 | calibrated | National elections in the OECD |
| in | Home ownership | 0.568 |  | 0.42 to 0.8 | emergent | OECD |

## Replayed studies (24 paired replicates)

| | Test | Model | 95% interval | Evidence range | Kind | Source |
|---|---|---|---|---|---|---|
| in | Crime elasticity to police | -0.4 | -0.453 to -0.349 | -0.8 to -0.25 | imposed | Chalfin & McCrary: about -0.5 (cost-weighted) |
| in | Crime elasticity to sentence length | -0.0649 | -0.0923 to -0.0379 | -0.25 to 0.05 | imposed | Nagin 1998; Chalfin & McCrary 2017: small |
| in | Participation effect of a $1,000/month trial | -0.0383 | -0.05 to -0.0267 | -0.065 to -0.015 | calibrated | Vivalt et al. 2024: -3.9 to -4.2 points |
| in | Multiplier of public investment | 0.932 | 0.596 to 1.27 | 0.5 to 2 | emergent | Gechert 2015: about 1.5; spending in general about 1 |
| in | Multiplier of transfers | 0.341 | -0.264 to 0.947 | 0.1 to 1.1 | emergent | Gechert 2015: 0.3-0.4 below spending; mean estimate about 0.4-0.7 |
| in | Emissions after a carbon price (+25% on fossil energy) | -0.203 | -0.209 to -0.196 | -0.21 to -0.04 | emergent | Doebbeling-Hildebrandt et al. 2024: -4% to -21% in the first years |
| in | Employment effect of a 30% higher minimum wage | -0.00908 | -0.0148 to -0.00339 | -0.015 to 0.01 | emergent | Dube & Zipperer 2024: most studies find none or small job losses |
| in | Deaths per 1000 in an unmitigated COVID-like wave | 8.19 | 7.63 to 8.74 | 2.5 to 12 | emergent | Early 2020 projections for rich countries: about 5-8 per 1000 |
| in | Same wave with a strict lockdown, share of deaths avoided | 0.827 |  | 0.3 to 1 | emergent | Direction and rough size only |
| in | gini_income: liberal_market / nordic | 1.24 |  | 1.08 to 20 | emergent | Nordic countries are more equal |
| in | trust: nordic / developing | 2.02 |  | 1.08 to 20 | emergent | Trust is highest in Nordic countries |
| in | prison: liberal_market / nordic | 7.31 |  | 1.08 to 20 | emergent | The US imprisons about 5-8 times more than Nordic countries |
| in | mobility_ige: liberal_market / nordic | 1.37 |  | 1.08 to 20 | emergent | Corak 2013: less mobility in the US than in Denmark |
