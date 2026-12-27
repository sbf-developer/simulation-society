# For AI agents working with this project

This is a simulated society. You can run it in two ways.

1. **MCP**: `.mcp.json` registers a server called `society`. Call its `guide` tool first.
2. **Shell** (any agent that can run commands):
   ```
   python -m society serve --no-browser &        # starts the shared world; the person can watch at http://localhost:8765
   python -m society tool                        # lists every tool with its arguments
   python -m society tool guide
   python -m society tool set_policy '{"levers": {"ubi": 0.15}}'
   python -m society tool advance '{"years": 5}'
   python -m society experiment experiments/basic_income.json
   ```

Rules for sound conclusions
- A single run proves nothing. Use `run_experiment` or an experiment file for any claim about what a policy causes, and report the 95% interval.
- Results are hypotheses from a model, not forecasts for a real country. `docs/VALIDATION.md` says what has been checked, `docs/PARAMETERS.md` which numbers are assumed.
- If a result matters, vary the assumed parameters behind it (they can be set like policies) and see whether it survives.

Changing the engine: edit `engine/`, run `python build.py` (or `--all` for every platform and the browser), then `python -m unittest discover tests` and `python -m society validate --quick`.
Money must balance: every payment needs a payer and a receiver, or `checkBalance()` and the tests will fail.
