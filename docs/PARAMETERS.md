# Levers, parameters and metrics

Generated from `engine/registry.hpp` and `engine/sim.hpp`.

## Policy levers

| Lever | Group | Default | Range | Unit | Meaning |
|---|---|---|---|---|---|
| `income_tax_low` | Taxes | 0.14 | 0 to 0.9 | rate | Income tax rate on earnings up to 0.8x the average wage, above the allowance |
| `income_tax_mid` | Taxes | 0.27 | 0 to 0.9 | rate | Income tax rate between 0.8x and 2x the average wage |
| `income_tax_top` | Taxes | 0.42 | 0 to 0.95 | rate | Income tax rate above 2x the average wage |
| `tax_allowance` | Taxes | 0.2 | 0 to 1.5 | x avg wage | Income below this is untaxed |
| `social_contributions` | Taxes | 0.13 | 0 to 0.5 | rate | Employer payroll contribution on top of gross wages |
| `vat` | Taxes | 0.15 | 0 to 0.6 | rate | Value added tax on household consumption (food at half rate) |
| `corporate_tax` | Taxes | 0.22 | 0 to 0.9 | rate | Tax on firm profits |
| `wealth_tax` | Taxes | 0 | 0 to 0.15 | per year | Annual tax on household net wealth above 20x annual average wage |
| `property_tax` | Taxes | 0.006 | 0 to 0.05 | per year | Annual tax on dwelling value |
| `inheritance_tax` | Taxes | 0.1 | 0 to 1 | rate | Tax on estates |
| `carbon_tax` | Environment | 0 | 0 to 5 | x base price | Tax per unit of fossil energy, as a multiple of the base energy price |
| `tariff` | Trade | 0.03 | 0 to 1 | rate | Tariff on all imports |
| `trade_openness` | Trade | 1 | 0 to 2 | index | 0 = autarky, 1 = typical open economy |
| `resource_royalty` | Taxes | 0.08 | 0 to 0.8 | rate | Royalty on revenue of energy and materials producers |
| `unemployment_benefit` | Welfare | 0.55 | 0 to 1 | replacement | Share of previous wage paid to the unemployed |
| `benefit_months` | Welfare | 12 | 0 to 60 | months | How long unemployment benefit lasts |
| `pension_rate` | Welfare | 0.45 | 0 to 1.2 | x own wage | Public pension as share of career wage |
| `retirement_age` | Welfare | 66 | 50 to 80 | years | Statutory retirement age |
| `child_benefit` | Welfare | 0.05 | 0 to 0.6 | x avg wage | Monthly benefit per child |
| `ubi` | Welfare | 0 | 0 to 1.5 | x avg wage | Unconditional monthly transfer to every adult |
| `social_floor` | Welfare | 0.2 | 0 to 1 | x avg wage | Means tested minimum income per adult equivalent |
| `housing_support` | Welfare | 0.2 | 0 to 1 | share | Share of rent above 30% of income covered by the state for poor renters |
| `public_housing` | Welfare | 0.1 | 0 to 1 | share | Share of the housing shortfall the state builds itself |
| `health_spending` | Services | 0.075 | 0 to 0.3 | share of GDP | Public health budget |
| `health_copay` | Services | 0.1 | 0 to 1 | share | Share of treatment cost paid by the patient |
| `education_spending` | Services | 0.052 | 0 to 0.25 | share of GDP | Public education budget |
| `tuition` | Services | 0.05 | 0 to 1.5 | x avg wage / yr | Yearly fee for tertiary education |
| `compulsory_age` | Services | 16 | 8 to 20 | years | Compulsory schooling until this age |
| `childcare` | Services | 0.5 | 0 to 1 | coverage | Subsidised childcare coverage; raises parental employment |
| `infrastructure` | Services | 0.03 | 0 to 0.2 | share of GDP | Public investment in infrastructure |
| `rnd_spending` | Services | 0.007 | 0 to 0.1 | share of GDP | Public research and development |
| `administration` | Services | 0.04 | 0 to 0.2 | share of GDP | Civil service, courts, tax administration and defence |
| `police_spending` | Law | 0.012 | 0 to 0.1 | share of GDP | Police budget |
| `sentence_severity` | Law | 1 | 0 to 10 | x base | Multiplier on prison sentences |
| `rehabilitation` | Law | 0.4 | 0 to 1 | intensity | Prison rehabilitation; lowers reoffending |
| `anti_corruption` | Law | 0.6 | 0 to 1 | effort | Auditing, prosecution and transparency effort |
| `property_rights` | Law | 0.85 | 0 to 1 | index | Contract enforcement and security of property |
| `anti_discrimination` | Law | 0.5 | 0 to 1 | enforcement | Enforcement against hiring discrimination |
| `min_wage` | Labour | 0.42 | 0 to 1.2 | x median wage | Statutory minimum wage |
| `labor_protection` | Labour | 0.4 | 0 to 1 | index | Difficulty of firing |
| `union_power` | Labour | 0.3 | 0 to 1 | index | Collective bargaining strength |
| `immigration` | Labour | 0.003 | 0 to 0.05 | of pop / yr | Immigrants admitted per year if the country is attractive |
| `rent_control` | Housing | 0 | 0 to 1 | strictness | Limits rent increases; reduces private building |
| `antitrust` | Markets | 0.5 | 0 to 1 | strictness | Limits markups of dominant firms |
| `policy_rate` | Money | -1 | -1 to 0.5 | per year | Central bank rate; -1 lets the bank follow a Taylor rule |
| `inflation_target` | Money | 0.02 | -0.02 to 0.2 | per year | Central bank inflation target |
| `capital_requirement` | Money | 0.08 | 0 to 0.5 | ratio | Bank capital requirement |
| `fiscal_rule` | Money | 1 | 0 to 1 | strength | Automatic tax adjustment that steers debt towards debt_target |
| `debt_target` | Money | 0.6 | 0 to 3 | x GDP | Public debt target |
| `renewable_subsidy` | Environment | 0.05 | 0 to 1 | share | Subsidy on renewable energy investment |
| `emission_standard` | Environment | 0.3 | 0 to 1 | strictness | Pollution limits on industry; cleaner air, higher cost |
| `land_protection` | Environment | 0.3 | 0 to 1 | strictness | Limits on logging and extraction |
| `vaccination` | Health | 0.4 | 0 to 1 | effort | Vaccination effort against circulating disease |
| `lockdown` | Health | 0 | 0 to 1 | strictness | Restrictions on contact, work and services |
| `press_freedom` | Politics | 0.9 | 0 to 1 | index | Free media; exposes corruption, fuels accountability |
| `media_polarization` | Politics | 0.3 | 0 to 1 | index | How strongly media pushes opinions apart |
| `repression` | Politics | 0.1 | 0 to 1 | index | Force used against protest |
| `democracy` | Politics | 1 | 0 to 1 | index | 1 = free elections, 0 = no elections |
| `election_years` | Politics | 4 | 1 to 20 | years | Years between elections |
| `voting_age` | Politics | 18 | 14 to 30 | years | Voting age |
| `elected_rule` | Politics | 0 | 0 to 1 | switch | 1 = the elected government sets unlocked levers itself according to its ideology |

## Behavioural parameters

**imposed**: taken from the study. **calibrated**: tuned until an outcome looked right. **assumed**: a judgement call, the first place to look if you doubt a result.

| Parameter | Default | Range | Kind | Source or meaning |
|---|---|---|---|---|
| `heritability` | 0.45 | 0 to 1 | imposed | Vukasovic & Bratko 2015: 40% for personality; Polderman et al. 2015: 49% across all traits |
| `assortative_mating` | 0.35 | 0 to 1 | assumed | Spouses correlate strongly on education, weakly on personality |
| `return_schooling` | 0.07 | 0 to 0.3 | calibrated | Direct productivity effect of a school year. With better job matches the total wage return comes out near the 9% of Psacharopoulos & Patrinos 2018 |
| `return_cognitive` | 0.1 | 0 to 0.5 | assumed | Wage return to one SD of cognitive skill, net of schooling |
| `return_conscientious` | 0.05 | 0 to 0.5 | assumed | Wage return to one SD of conscientiousness |
| `experience_gain` | 0.028 | 0 to 0.1 | assumed | Mincer experience profile, linear term |
| `experience_decay` | 0.00045 | 0 to 0.002 | assumed | Mincer experience profile, quadratic term |
| `wage_shock_sd` | 0.5 | 0 to 1 | calibrated | Residual wage dispersion; tuned to disposable income Gini |
| `gender_wage_gap` | 0.08 | 0 to 0.5 | assumed | Unexplained gender wage gap |
| `minority_penalty` | 0.25 | 0 to 1 | assumed | Lower hiring odds for the minority culture without enforcement (correspondence studies) |
| `wage_curve` | -0.1 | -0.5 to 0 | imposed | Blanchflower & Oswald 1994, 2005: unemployment elasticity of pay about -0.1 |
| `phillips_slope` | 0.8 | 0 to 3 | calibrated | Yearly wage growth response to the unemployment gap |
| `natural_unemployment` | 0.055 | 0.01 to 0.2 | calibrated | Unemployment at which wage pressure is neutral |
| `downward_rigidity` | 0.8 | 0 to 1 | assumed | Share of downward wage pressure that firms do not pass on |
| `separation_rate` | 0.015 | 0 to 0.1 | calibrated | Monthly voluntary job separation |
| `search_intensity` | 1 | 0 to 5 | calibrated | Job applications per searcher, relative |
| `labor_demand_elasticity` | 0.3 | 0 to 2 | imposed | Hamermesh 1993: output-constant labour demand elasticity about -0.3 |
| `price_change_prob` | 0.11 | 0.01 to 1 | imposed | Nakamura & Steinsson 2008: 9-12% of regular consumer prices change per month |
| `price_elasticity` | 3 | 0.5 to 10 | assumed | Buyers' response to one firm's relative price |
| `markup` | 0.26 | 0 to 1 | calibrated | Average desired markup over unit cost |
| `capital_share` | 0.3 | 0.1 to 0.6 | assumed | Capital exponent in production |
| `depreciation` | 0.0065 | 0 to 0.05 | assumed | Monthly depreciation of productive capital (about 7.5% per year) |
| `invest_rate_sensitivity` | 1.2 | 0 to 10 | calibrated | Response of desired capital to the real interest rate |
| `tfp_growth` | 0.01 | 0 to 0.1 | imposed | Long-run frontier productivity growth, about 1% per year in rich countries |
| `rnd_return` | 0.35 | 0 to 3 | assumed | Extra frontier growth per unit R&D/GDP |
| `innovation_sd` | 0.017 | 0 to 0.2 | calibrated | Monthly idiosyncratic productivity shock of firms; generates the firm size distribution |
| `mpc_transitory` | 0.45 | 0 to 1 | calibrated | Share of a transitory income change spent quickly by an average household; literature spans roughly 0.2-0.6 |
| `mpc_wealth` | 0.055 | 0 to 0.5 | assumed | Yearly spending out of wealth above target buffer |
| `buffer_months` | 7.5 | 0 to 48 | calibrated | Target liquid buffer of an average household, months of income |
| `income_effect_labor` | 0.2 | 0 to 2 | calibrated | Drop in participation per unit of unearned income / average wage; tuned to Vivalt et al. 2024 |
| `energy_elasticity` | 0.45 | 0 to 2 | imposed | Long-run price elasticity of energy demand |
| `trade_elasticity` | 1.5 | 0 to 8 | assumed | Armington elasticity of imports and exports |
| `gompertz_slope` | 0.09 | 0.05 to 0.15 | imposed | Adult mortality doubles about every 8 years |
| `mortality_scale` | 1 | 0.2 to 5 | calibrated | Overall mortality level |
| `income_mortality_m` | 0.33 | 0 to 1 | calibrated | Male mortality change per SD of income; tuned to Chetty et al. 2016 (14.6-year gap) |
| `income_mortality_f` | 0.225 | 0 to 1 | calibrated | Female, same (10.1-year gap) |
| `fertility_scale` | 0.5 | 0 to 4 | calibrated | Scales the age-specific fertility schedule |
| `divorce_rate` | 0.018 | 0 to 0.2 | assumed | Yearly divorce hazard of an average couple |
| `crime_base` | 1 | 0 to 10 | calibrated | Scales offending propensity |
| `crime_police_elasticity` | 0.45 | 0 to 2 | imposed | Chalfin & McCrary: cost-weighted crime falls about 0.5% per 1% more police; part of it emerges from incapacitation |
| `crime_severity_elasticity` | 0.05 | 0 to 1 | imposed | Nagin 1998, Chalfin & McCrary 2017: little response to sentence severity |
| `crime_poverty` | 0.45 | 0 to 3 | assumed | Offending response to low income |
| `protest_threshold` | 0.1 | 0 to 1 | imposed | Epstein 2002: activation threshold T = 0.1 |
| `repression_k` | 2.3 | 0 to 10 | imposed | Epstein 2002: arrest probability constant |
| `revolt_share` | 0.035 | 0.005 to 0.5 | imposed | Chenoweth & Stephan: campaigns past 3.5% active participation rarely fail |
| `opinion_mu` | 0.06 | 0 to 0.5 | assumed | Deffuant et al. 2000: convergence step per discussion |
| `opinion_epsilon` | 0.5 | 0.05 to 2 | assumed | Deffuant et al. 2000: confidence bound |
| `economic_voting` | 1.6 | 0 to 10 | assumed | Weight of economic performance in the vote |
| `happiness_income` | 0.55 | 0 to 3 | assumed | Life satisfaction points per log unit of income |
| `happiness_unemployment` | -0.7 | -3 to 0 | imposed | Within-person studies: at least -0.6 on a 0-10 scale beyond lost income |
| `warming_per_year` | 0.025 | 0 to 0.2 | imposed | Exogenous global warming trend, degrees C per year |
| `crop_loss_per_degree` | 0.06 | 0 to 0.5 | assumed | Yield loss per degree C of local warming |
| `import_share` | 0.22 | 0 to 0.9 | calibrated | Baseline import share of tradable demand |
| `work_contact` | 0.42 | 0 to 2 | assumed | Relative infection pressure at work and school |

## Metrics

| Metric | Group | Unit | Meaning |
|---|---|---|---|
| `population` | People | people | Living population |
| `births` | People | per 1000/yr | Birth rate, last 12 months |
| `deaths` | People | per 1000/yr | Death rate, last 12 months |
| `fertility` | People | children | Total fertility rate, last 3 years |
| `life_expectancy` | People | years | Period life expectancy at birth, last 10 years |
| `median_age` | People | years | Median age |
| `net_migration` | People | per 1000/yr | Net migration, last 12 months |
| `happiness` | Wellbeing | 0-10 | Mean adult life satisfaction |
| `trust` | Wellbeing | 0-1 | Mean generalised trust |
| `health` | Wellbeing | 0-1 | Mean health |
| `stress` | Wellbeing | 0-1 | Mean adult stress |
| `gdp` | Economy | start = 100 | Real GDP, first month after burn-in = 100 |
| `gdp_per_capita` | Economy | start = 100 | Real GDP per person, first month after burn-in = 100 |
| `growth` | Economy | per year | Real GDP growth, year on year |
| `inflation` | Economy | per year | Consumer price inflation, year on year |
| `price_level` | Economy | index | Consumer price index |
| `interest_rate` | Economy | per year | Central bank rate |
| `avg_wage` | Economy | money/month | Average gross wage |
| `real_wage` | Economy | index | Average wage over consumer prices |
| `consumption_share` | Economy | of GDP | Household consumption |
| `investment_share` | Economy | of GDP | Private investment |
| `government_share` | Economy | of GDP | Government consumption and investment |
| `exports_share` | Economy | of GDP | Exports |
| `imports_share` | Economy | of GDP | Imports |
| `productivity` | Economy | index | Average firm technology level |
| `firms` | Economy | count | Active private firms |
| `bankruptcies` | Economy | per year | Share of firms failing, last 12 months |
| `private_debt` | Economy | of GDP | Household and firm bank debt |
| `house_price` | Economy | x yearly wage | Average dwelling price over yearly average wage |
| `unemployment` | Work | rate | Unemployed over labour force |
| `employment` | Work | rate | Employed share of people aged 20-64 |
| `participation` | Work | rate | Labour force share of people aged 20-64 |
| `vacancy_rate` | Work | rate | Open vacancies over jobs |
| `wage_min_ratio` | Work | ratio | Share of workers paid at the minimum wage |
| `gini_income` | Inequality | 0-1 | Gini of equivalised disposable household income |
| `gini_market` | Inequality | 0-1 | Gini of equivalised market income |
| `gini_wealth` | Inequality | 0-1 | Gini of household net wealth |
| `top10_income` | Inequality | share | Income share of the top 10% |
| `top1_wealth` | Inequality | share | Wealth share of the top 1% |
| `poverty` | Inequality | rate | People below 50% of median disposable income |
| `food_insecurity` | Inequality | rate | People in households that cannot buy enough food |
| `homeless` | Inequality | rate | People without a home |
| `mobility_ige` | Inequality | elasticity | Slope of child on parent log earnings (higher = less mobility) |
| `home_ownership` | Inequality | rate | Households that own their home |
| `gov_revenue` | State | of GDP | Government revenue |
| `gov_spending` | State | of GDP | Government spending including interest |
| `deficit` | State | of GDP | Government deficit, last 12 months |
| `debt` | State | of GDP | Government debt |
| `tax_adjustment` | State | multiplier | Multiplier the fiscal rule currently applies to tax rates |
| `spending_adjustment` | State | multiplier | Multiplier the fiscal rule currently applies to public budgets |
| `corruption` | State | 0-1 | Corruption level |
| `health_access` | Services | 0-1 | Share of needed care delivered |
| `school_quality` | Services | index | Teaching resources per pupil against the reference |
| `education_years` | Services | years | Mean schooling of people aged 25-64 |
| `tertiary` | Services | rate | People aged 25-40 with 15+ years of schooling |
| `crime` | Law | per 1000/yr | Offences, last 12 months |
| `violent_crime` | Law | per 1000/yr | Violent offences, last 12 months |
| `prison` | Law | per 100k | Prisoners |
| `clearance` | Law | rate | Offences leading to conviction, last 12 months |
| `approval` | Politics | 0-1 | Adults who approve of the government |
| `polarization` | Politics | sd | Spread of political opinion |
| `gov_economic` | Politics | -1..1 | Economic position of the government (left to right) |
| `gov_social` | Politics | -1..1 | Social position of the government (liberal to conservative) |
| `turnout` | Politics | rate | Turnout at the last election |
| `protesters` | Politics | rate | Adults protesting this month |
| `regime` | Politics | 0-1 | Effective level of democracy |
| `emissions` | Environment | index | Fossil emissions per person, base about 1 |
| `renewables` | Environment | share | Renewable share of energy |
| `energy_price` | Environment | real index | Energy price over consumer prices |
| `food_price` | Environment | real index | Food price over consumer prices |
| `pollution` | Environment | index | Air pollution where people live |
| `forest` | Environment | of initial | Standing forest |
| `fossil_reserves` | Environment | of initial | Remaining fossil reserves |
| `ore_reserves` | Environment | of initial | Remaining ore reserves |
| `temperature` | Environment | deg C | Warming since the start |
| `harvest` | Environment | index | Growing conditions, 1 = normal |
| `infected` | Health | rate | Currently infected |
| `epidemic_deaths` | Health | per 1000/yr | Deaths from infection, last 12 months |
