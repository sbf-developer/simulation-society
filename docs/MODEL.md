# How the model works

One tick is a day, a month has 30 days, a year 360. Infection runs daily, schools and wealth measurement yearly or monthly, everything else monthly. The state of the world lives in one C++ object, so a world can be copied exactly. That copy is what makes counterfactuals possible.

## What exists

| Thing | What it carries |
|---|---|
| Person | Age, sex, parents, nine inherited traits (Big Five, cognitive skill, risk tolerance, patience, altruism), schooling, skill, job, wage, health, chronic illness, infection, stress, life satisfaction, trust, two political opinions, party, grievance, convictions, up to eight friends, a life story |
| Household | Members, deposits, mortgage, consumer loan, shares, home, habitual income |
| Dwelling | Town, quality, owner, tenant |
| Firm | One of seven sectors, workers, capital, technology, price, wage level, stocks of inputs and output, loan, owner |
| Public employer | Hospital, school, police and administration in each town |
| Bank and central bank, state, five parties, rest of the world | |
| Land | Height, soil, forest, ore, rivers, towns, streets and roads |

## What happens each month

1. **Environment.** Rain follows an autocorrelated process, warming follows an outside trend, forests regrow and are logged, reserves deplete, disasters strike more often in a warmer world.
2. **Central bank.** A Taylor rule with inertia, unless you fix the rate.
3. **Firms plan.** Expected demand sets output. Output, technology and capital set the staff wanted. Wages follow expected inflation, productivity, slack, unfilled vacancies, unions and the minimum wage, and resist falling.
4. **Labour market.** People decide whether to work given wealth, transfers, children, health and age. Searchers compare a handful of vacancies in their town and sometimes elsewhere. Records, discrimination and long unemployment lower the odds.
5. **Production.** Cobb-Douglas in effective labour and capital, limited by inputs from other sectors, harvest, depletion, infrastructure, corruption, strikes and lockdowns.
6. **Households.** Wages, benefits, pensions, rents, interest and dividends come in; tax goes out. Spending follows habitual income, a cash buffer that depends on patience, and basic needs first.
7. **Goods markets.** Households, firms, the state and foreigners buy from firms in proportion to capacity and price. Shortages ration buyers, spill into imports and push prices up.
8. **Settlement.** Prices change with a probability near the measured frequency. Firms pay interest, tax and dividends, invest, borrow, fail and are founded. Technology drifts at random and spreads from the leaders.
9. **Housing.** Prices react to vacancies and interest rates, people buy, get evicted, and new homes are built when it pays or the state builds.
10. **Bank and treasury.** Loans create deposits. Deficits become bonds. A fiscal rule moves taxes first and spending second. The bank can need rescue and the state can default.
11. **Health, birth, death, love, moving.** Mortality is Gompertz with income, illness, care, pollution and stress. Fertility depends on age, partner, earlier children, schooling, childcare and confidence.
12. **Crime and justice.** Offending depends on age, sex, traits, income, work, friends, trust and the chance of being caught. Conviction leads to a record and sometimes prison.
13. **Minds.** Life satisfaction, stress, trust and opinions update. Friends pull each other's opinions together when they are close enough, and polarised media push distant ones apart.
14. **Politics.** Approval, protest (Epstein's civil violence rule), elections with coalition building, falling governments, coups and revolutions. If you switch on `elected_rule`, the winners change the levers you have not locked.

## Accounting

Every payment has a payer and a receiver. Deposits plus bank equity equal loans plus government bonds plus net foreign assets at all times. The tests check this in every country type through every shock.

## Chance

Decisions by a person draw on a number computed from the seed, the person, the day and the kind of decision. Two copies of a world therefore share the same luck until something differs. This makes paired experiments far more precise than independent runs. The same seed gives the same history on the same engine build; different platforms may drift apart through rounding.

## What it cannot do

- **Predict.** It is a structured way to ask what could follow from what. It is not fitted to any country's data; the profiles are sketches that share one set of behavioural parameters.
- **Escape its assumptions.** Family advantage is assumed to weaken with childcare, schools and cheap tuition. Corruption is assumed to follow auditing, press freedom and democracy. Results that flow from such links restate the assumption. `docs/PARAMETERS.md` marks which numbers are assumed, and several smaller coefficients sit in the engine code without a source.
- **Cover everything.** Missing or very coarse: war, organised religion, real courts and legislatures, financial markets beyond one bank, exchange rate crises, hours of work beyond a simple adjustment, sexual orientation, care for the elderly, detailed ecology, firms spanning several towns, and social media as more than one dial.
- **Speak about small groups.** With 5,000 people the richest 1% is about 20 households. Use bigger worlds for tails.
- **Settle causal debates.** Where a lever has a built-in elasticity from the literature (police, sentences, energy prices), the experiment returns the literature's answer plus side effects.
- **Trust AI citizens as data.** An AI can take over a few people. Its choices are plausible stories, and reviews of such simulations name validation as their central unsolved problem.
