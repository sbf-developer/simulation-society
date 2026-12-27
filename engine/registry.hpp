// Every lever and behavioural parameter in the model lives here, by name, with range, unit and provenance.
// Agents, the CLI, the viewer and the docs all read this one table.
#pragma once
// X(name, group, default, min, max, unit, description)
#define POLICIES(X) \
 X(income_tax_low,"Taxes",0.14,0,0.9,"rate","Income tax rate on earnings up to 0.8x the average wage, above the allowance")\
 X(income_tax_mid,"Taxes",0.27,0,0.9,"rate","Income tax rate between 0.8x and 2x the average wage")\
 X(income_tax_top,"Taxes",0.42,0,0.95,"rate","Income tax rate above 2x the average wage")\
 X(tax_allowance,"Taxes",0.20,0,1.5,"x avg wage","Income below this is untaxed")\
 X(social_contributions,"Taxes",0.13,0,0.5,"rate","Employer payroll contribution on top of gross wages")\
 X(vat,"Taxes",0.15,0,0.6,"rate","Value added tax on household consumption (food at half rate)")\
 X(corporate_tax,"Taxes",0.22,0,0.9,"rate","Tax on firm profits")\
 X(wealth_tax,"Taxes",0.0,0,0.15,"per year","Annual tax on household net wealth above 20x annual average wage")\
 X(property_tax,"Taxes",0.006,0,0.05,"per year","Annual tax on dwelling value")\
 X(inheritance_tax,"Taxes",0.10,0,1,"rate","Tax on estates")\
 X(carbon_tax,"Environment",0.0,0,5,"x base price","Tax per unit of fossil energy, as a multiple of the base energy price")\
 X(tariff,"Trade",0.03,0,1,"rate","Tariff on all imports")\
 X(trade_openness,"Trade",1.0,0,2,"index","0 = autarky, 1 = typical open economy")\
 X(resource_royalty,"Taxes",0.08,0,0.8,"rate","Royalty on revenue of energy and materials producers")\
 X(unemployment_benefit,"Welfare",0.55,0,1,"replacement","Share of previous wage paid to the unemployed")\
 X(benefit_months,"Welfare",12,0,60,"months","How long unemployment benefit lasts")\
 X(pension_rate,"Welfare",0.45,0,1.2,"x own wage","Public pension as share of career wage")\
 X(retirement_age,"Welfare",66,50,80,"years","Statutory retirement age")\
 X(child_benefit,"Welfare",0.05,0,0.6,"x avg wage","Monthly benefit per child")\
 X(ubi,"Welfare",0.0,0,1.5,"x avg wage","Unconditional monthly transfer to every adult")\
 X(social_floor,"Welfare",0.20,0,1,"x avg wage","Means tested minimum income per adult equivalent")\
 X(housing_support,"Welfare",0.2,0,1,"share","Share of rent above 30% of income covered by the state for poor renters")\
 X(public_housing,"Welfare",0.1,0,1,"share","Share of the housing shortfall the state builds itself")\
 X(health_spending,"Services",0.075,0,0.3,"share of GDP","Public health budget")\
 X(health_copay,"Services",0.10,0,1,"share","Share of treatment cost paid by the patient")\
 X(education_spending,"Services",0.052,0,0.25,"share of GDP","Public education budget")\
 X(tuition,"Services",0.05,0,1.5,"x avg wage / yr","Yearly fee for tertiary education")\
 X(compulsory_age,"Services",16,8,20,"years","Compulsory schooling until this age")\
 X(childcare,"Services",0.5,0,1,"coverage","Subsidised childcare coverage; raises parental employment")\
 X(infrastructure,"Services",0.03,0,0.2,"share of GDP","Public investment in infrastructure")\
 X(rnd_spending,"Services",0.007,0,0.1,"share of GDP","Public research and development")\
 X(administration,"Services",0.04,0,0.2,"share of GDP","Civil service, courts, tax administration and defence")\
 X(police_spending,"Law",0.012,0,0.1,"share of GDP","Police budget")\
 X(sentence_severity,"Law",1.0,0,10,"x base","Multiplier on prison sentences")\
 X(rehabilitation,"Law",0.4,0,1,"intensity","Prison rehabilitation; lowers reoffending")\
 X(anti_corruption,"Law",0.6,0,1,"effort","Auditing, prosecution and transparency effort")\
 X(property_rights,"Law",0.85,0,1,"index","Contract enforcement and security of property")\
 X(anti_discrimination,"Law",0.5,0,1,"enforcement","Enforcement against hiring discrimination")\
 X(min_wage,"Labour",0.42,0,1.2,"x median wage","Statutory minimum wage")\
 X(labor_protection,"Labour",0.4,0,1,"index","Difficulty of firing")\
 X(union_power,"Labour",0.3,0,1,"index","Collective bargaining strength")\
 X(immigration,"Labour",0.003,0,0.05,"of pop / yr","Immigrants admitted per year if the country is attractive")\
 X(rent_control,"Housing",0.0,0,1,"strictness","Limits rent increases; reduces private building")\
 X(antitrust,"Markets",0.5,0,1,"strictness","Limits markups of dominant firms")\
 X(policy_rate,"Money",-1,-1,0.5,"per year","Central bank rate; -1 lets the bank follow a Taylor rule")\
 X(inflation_target,"Money",0.02,-0.02,0.2,"per year","Central bank inflation target")\
 X(capital_requirement,"Money",0.08,0,0.5,"ratio","Bank capital requirement")\
 X(fiscal_rule,"Money",1.0,0,1,"strength","Automatic tax adjustment that steers debt towards debt_target")\
 X(debt_target,"Money",0.6,0,3,"x GDP","Public debt target")\
 X(renewable_subsidy,"Environment",0.05,0,1,"share","Subsidy on renewable energy investment")\
 X(emission_standard,"Environment",0.3,0,1,"strictness","Pollution limits on industry; cleaner air, higher cost")\
 X(land_protection,"Environment",0.3,0,1,"strictness","Limits on logging and extraction")\
 X(vaccination,"Health",0.4,0,1,"effort","Vaccination effort against circulating disease")\
 X(lockdown,"Health",0.0,0,1,"strictness","Restrictions on contact, work and services")\
 X(press_freedom,"Politics",0.9,0,1,"index","Free media; exposes corruption, fuels accountability")\
 X(media_polarization,"Politics",0.3,0,1,"index","How strongly media pushes opinions apart")\
 X(repression,"Politics",0.1,0,1,"index","Force used against protest")\
 X(democracy,"Politics",1.0,0,1,"index","1 = free elections, 0 = no elections")\
 X(election_years,"Politics",4,1,20,"years","Years between elections")\
 X(voting_age,"Politics",18,14,30,"years","Voting age")\
 X(elected_rule,"Politics",0,0,1,"switch","1 = the elected government sets unlocked levers itself according to its ideology")

// X(name, default, min, max, kind, source)   kind: imposed (taken from the study), calibrated (tuned), assumed
#define PARAMS(X) \
 X(heritability,0.45,0,1,"imposed","Vukasovic & Bratko 2015: 40% for personality; Polderman et al. 2015: 49% across all traits")\
 X(assortative_mating,0.35,0,1,"assumed","Spouses correlate strongly on education, weakly on personality")\
 X(return_schooling,0.07,0,0.3,"calibrated","Direct productivity effect of a school year. With better job matches the total wage return comes out near the 9% of Psacharopoulos & Patrinos 2018")\
 X(return_cognitive,0.10,0,0.5,"assumed","Wage return to one SD of cognitive skill, net of schooling")\
 X(return_conscientious,0.05,0,0.5,"assumed","Wage return to one SD of conscientiousness")\
 X(experience_gain,0.028,0,0.1,"assumed","Mincer experience profile, linear term")\
 X(experience_decay,0.00045,0,0.002,"assumed","Mincer experience profile, quadratic term")\
 X(wage_shock_sd,0.50,0,1,"calibrated","Residual wage dispersion; tuned to disposable income Gini")\
 X(gender_wage_gap,0.08,0,0.5,"assumed","Unexplained gender wage gap")\
 X(minority_penalty,0.25,0,1,"assumed","Lower hiring odds for the minority culture without enforcement (correspondence studies)")\
 X(wage_curve,-0.10,-0.5,0,"imposed","Blanchflower & Oswald 1994, 2005: unemployment elasticity of pay about -0.1")\
 X(phillips_slope,0.80,0,3,"calibrated","Yearly wage growth response to the unemployment gap")\
 X(natural_unemployment,0.055,0.01,0.2,"calibrated","Unemployment at which wage pressure is neutral")\
 X(downward_rigidity,0.8,0,1,"assumed","Share of downward wage pressure that firms do not pass on")\
 X(separation_rate,0.015,0,0.1,"calibrated","Monthly voluntary job separation")\
 X(search_intensity,1.0,0,5,"calibrated","Job applications per searcher, relative")\
 X(labor_demand_elasticity,0.3,0,2,"imposed","Hamermesh 1993: output-constant labour demand elasticity about -0.3")\
 X(price_change_prob,0.11,0.01,1,"imposed","Nakamura & Steinsson 2008: 9-12% of regular consumer prices change per month")\
 X(price_elasticity,3.0,0.5,10,"assumed","Buyers' response to one firm's relative price")\
 X(markup,0.26,0,1,"calibrated","Average desired markup over unit cost")\
 X(capital_share,0.30,0.1,0.6,"assumed","Capital exponent in production")\
 X(depreciation,0.0065,0,0.05,"assumed","Monthly depreciation of productive capital (about 7.5% per year)")\
 X(invest_rate_sensitivity,1.2,0,10,"calibrated","Response of desired capital to the real interest rate")\
 X(tfp_growth,0.010,0,0.1,"imposed","Long-run frontier productivity growth, about 1% per year in rich countries")\
 X(rnd_return,0.35,0,3,"assumed","Extra frontier growth per unit R&D/GDP")\
 X(innovation_sd,0.017,0,0.2,"calibrated","Monthly idiosyncratic productivity shock of firms; generates the firm size distribution")\
 X(mpc_transitory,0.45,0,1,"calibrated","Share of a transitory income change spent quickly by an average household; literature spans roughly 0.2-0.6")\
 X(mpc_wealth,0.055,0,0.5,"assumed","Yearly spending out of wealth above target buffer")\
 X(buffer_months,7.5,0,48,"calibrated","Target liquid buffer of an average household, months of income")\
 X(income_effect_labor,0.20,0,2,"calibrated","Drop in participation per unit of unearned income / average wage; tuned to Vivalt et al. 2024")\
 X(energy_elasticity,0.45,0,2,"imposed","Long-run price elasticity of energy demand")\
 X(trade_elasticity,1.5,0,8,"assumed","Armington elasticity of imports and exports")\
 X(gompertz_slope,0.09,0.05,0.15,"imposed","Adult mortality doubles about every 8 years")\
 X(mortality_scale,1.0,0.2,5,"calibrated","Overall mortality level")\
 X(income_mortality_m,0.33,0,1,"calibrated","Male mortality change per SD of income; tuned to Chetty et al. 2016 (14.6-year gap)")\
 X(income_mortality_f,0.225,0,1,"calibrated","Female, same (10.1-year gap)")\
 X(fertility_scale,0.50,0,4,"calibrated","Scales the age-specific fertility schedule")\
 X(divorce_rate,0.018,0,0.2,"assumed","Yearly divorce hazard of an average couple")\
 X(crime_base,1.0,0,10,"calibrated","Scales offending propensity")\
 X(crime_police_elasticity,0.45,0,2,"imposed","Chalfin & McCrary: cost-weighted crime falls about 0.5% per 1% more police; part of it emerges from incapacitation")\
 X(crime_severity_elasticity,0.05,0,1,"imposed","Nagin 1998, Chalfin & McCrary 2017: little response to sentence severity")\
 X(crime_poverty,0.45,0,3,"assumed","Offending response to low income")\
 X(protest_threshold,0.10,0,1,"imposed","Epstein 2002: activation threshold T = 0.1")\
 X(repression_k,2.3,0,10,"imposed","Epstein 2002: arrest probability constant")\
 X(revolt_share,0.035,0.005,0.5,"imposed","Chenoweth & Stephan: campaigns past 3.5% active participation rarely fail")\
 X(opinion_mu,0.06,0,0.5,"assumed","Deffuant et al. 2000: convergence step per discussion")\
 X(opinion_epsilon,0.5,0.05,2,"assumed","Deffuant et al. 2000: confidence bound")\
 X(economic_voting,1.6,0,10,"assumed","Weight of economic performance in the vote")\
 X(happiness_income,0.55,0,3,"assumed","Life satisfaction points per log unit of income")\
 X(happiness_unemployment,-0.7,-3,0,"imposed","Within-person studies: at least -0.6 on a 0-10 scale beyond lost income")\
 X(warming_per_year,0.025,0,0.2,"imposed","Exogenous global warming trend, degrees C per year")\
 X(crop_loss_per_degree,0.06,0,0.5,"assumed","Yield loss per degree C of local warming")\
 X(import_share,0.22,0,0.9,"calibrated","Baseline import share of tradable demand")\
 X(work_contact,0.42,0,2,"assumed","Relative infection pressure at work and school")
