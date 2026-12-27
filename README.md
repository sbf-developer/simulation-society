# Simulation Society

An artificial society you can watch, govern, live in and experiment on. Every person, household and firm is simulated one by one: they inherit temperaments, go to school, look for work, fall in love, borrow, vote, protest, break the law, fall ill, have children and die. You look down on it in 3D. You or an AI agent change the rules and see what follows.

![A town at midday](docs/town.jpg)

## Start

You need Python 3.9 or newer. There is nothing to install.

```
git clone https://github.com/sbf-developer/simulation-society
cd simulation-society
python -m society
```

The world opens at http://localhost:8765. On a Mac or Linux the command may be `python3`.

Click a person to read their life story, or a building to see who lives or works there. Colour the map by income, health, politics or infection. Change policies, cause shocks, and press *Compare with an untouched twin* to see what would have happened anyway.

## Let an AI run it

**Claude Code**: open it in this folder. The project registers itself as an MCP server (approve it when asked). Then say what you want, for example: *Halve poverty within ten years without raising debt. Test your ideas as experiments first.* Keep http://localhost:8765 open and watch it happen. On Windows, change `python3` to `python` in `.mcp.json` if it does not start.

**Any other MCP client** (Claude Desktop, Codex, Cursor and more): add a server with the command `python3`, the arguments `-m society mcp`, and this folder as working directory.

**An agent that can only run commands** (ChatGPT, DeepSeek or others in a terminal): point it to `AGENTS.md`.

**An API key**, without any agent program:

```
export DEEPSEEK_API_KEY=...        # or ANTHROPIC_API_KEY, OPENAI_API_KEY, OPENROUTER_API_KEY
python -m society govern "Raise life satisfaction as far as you can" --provider deepseek --model NAME
python -m society inhabit --people 6 --provider anthropic      # an AI decides for six citizens
python -m society govern "..." --provider ollama --model NAME  # a model on your own computer
```

Leave out `--model` to see which ones your key can use. API calls cost money.

## Run experiments

```
python -m society experiment experiments/police_or_prison.json --csv results.csv
```

Every arm starts from an exact copy of the same society with the same luck, repeated over many seeds. You get effects with 95% intervals. Copy one of the files in `experiments/` to write your own, or use Python:

```python
from society import World
w = World("nordic", population=10000, seed=4)
twin = w.clone()
w.set("wealth_tax", 0.03).step(years=10)
twin.step(years=10)
print(w.metrics()["gini_wealth"], twin.metrics()["gini_wealth"])
```

## How far to trust it

The books balance to rounding error, and most of the published figures it has been compared with fall in range, including replays of studies on policing, cash transfers, minimum wages, public spending, carbon prices and a pandemic. The misses are listed too. But the model was tuned while watching those figures, many links are assumptions, and it is not fitted to any real country. Use it to form and stress-test ideas. Do not use it to forecast.

- [How the model works and what it cannot do](docs/MODEL.md)
- [How it compares with evidence](docs/VALIDATION.md)
- [Every lever, parameter and source](docs/PARAMETERS.md)

## Inside

| Folder | Content |
|---|---|
| `engine/` | The simulation, in C++ without dependencies |
| `society/` | Python binding, server, MCP, agents, experiments, validation, and prebuilt engines for Windows, macOS and Linux |
| `viewer/` | The 3D world. It also runs without a server, with the engine compiled to WebAssembly |
| `tests/` | `python -m unittest discover tests` |

C++ does the simulating because millions of small decisions need speed: a decade for 4,000 people takes about a second. Python carries the harness because every AI tool speaks it. The browser draws the world because it needs no installation.
