"""Built-in agents that talk to an AI API directly: a governor that runs the country, and citizens that live in it."""
import json
import os
import urllib.error
import urllib.request

from .core import ACTIONS
from .tools import GUIDE, TOOLS

PROVIDERS = {  # name: (style, base url, key variable, default model)
    "anthropic": ("anthropic", "https://api.anthropic.com/v1", "ANTHROPIC_API_KEY", "claude-sonnet-5-6"),
    "openai": ("openai", "https://api.openai.com/v1", "OPENAI_API_KEY", None),
    "deepseek": ("openai", "https://api.deepseek.com/v1", "DEEPSEEK_API_KEY", None),
    "openrouter": ("openai", "https://openrouter.ai/api/v1", "OPENROUTER_API_KEY", None),
    "ollama": ("openai", "http://localhost:11434/v1", None, None),
}


class Model:
    def __init__(self, provider, model=None, base_url=None):
        if provider not in PROVIDERS:
            raise SystemExit(f"Unknown provider {provider}. Choose from {', '.join(PROVIDERS)}")
        self.style, url, key, default = PROVIDERS[provider]
        self.url = (base_url or url).rstrip("/")
        self.key = os.environ.get(key, "") if key else ""
        if key and not self.key:
            raise SystemExit(f"Set the environment variable {key} first")
        self.model = model or default
        self.tokens = 0
        if not self.model:
            names = [m["id"] for m in self._send("/models").get("data", [])]
            raise SystemExit("Pick a model with --model. This key can use: " + (", ".join(sorted(names)[:60]) or "nothing"))

    def _send(self, path, body=None):
        head = {"Content-Type": "application/json", "User-Agent": "simulation-society"}
        if self.style == "anthropic":
            head.update({"x-api-key": self.key, "anthropic-version": "2023-06-01"})
        elif self.key:
            head["Authorization"] = "Bearer " + self.key
        req = urllib.request.Request(self.url + path, json.dumps(body).encode() if body else None, head)
        try:
            return json.load(urllib.request.urlopen(req, timeout=600))
        except urllib.error.HTTPError as e:
            raise SystemExit(f"The AI service answered {e.code}: {e.read().decode('utf-8', 'replace')[:500]}") from None
        except urllib.error.URLError as e:
            raise SystemExit(f"Cannot reach {self.url}: {e.reason}") from None

    def turn(self, system, messages, tools=()):
        """messages are neutral: {"role": "user", "text"}, {"role": "assistant", "text", "calls"}, {"role": "tools", "results"}.
        Returns (text, [(id, name, args)])."""
        if self.style == "anthropic":
            ms = []
            for m in messages:
                if m["role"] == "user":
                    ms.append({"role": "user", "content": m["text"]})
                elif m["role"] == "assistant":
                    ms.append({"role": "assistant", "content": m["raw"]})
                else:
                    ms.append({"role": "user", "content": [{"type": "tool_result", "tool_use_id": i, "content": t} for i, t in m["results"]]})
            body = {"model": self.model, "max_tokens": 8000, "system": system, "messages": ms}
            if tools:
                body["tools"] = [{"name": n, "description": d, "input_schema": s} for n, d, s in tools]
            r = self._send("/messages", body)
            self.tokens += sum(r.get("usage", {}).get(k, 0) for k in ("input_tokens", "output_tokens"))
            text = "".join(b.get("text", "") for b in r["content"] if b["type"] == "text")
            return text, [(b["id"], b["name"], b["input"]) for b in r["content"] if b["type"] == "tool_use"], r["content"]
        ms = [{"role": "system", "content": system}]
        for m in messages:
            if m["role"] == "user":
                ms.append({"role": "user", "content": m["text"]})
            elif m["role"] == "assistant":
                ms.append(m["raw"])
            else:
                ms += [{"role": "tool", "tool_call_id": i, "content": t} for i, t in m["results"]]
        body = {"model": self.model, "messages": ms}
        if tools:
            body["tools"] = [{"type": "function", "function": {"name": n, "description": d, "parameters": s}} for n, d, s in tools]
        r = self._send("/chat/completions", body)
        self.tokens += r.get("usage", {}).get("total_tokens", 0)
        msg = r["choices"][0]["message"]
        calls = []
        for c in msg.get("tool_calls") or []:
            try:
                args = json.loads(c["function"]["arguments"] or "{}")
            except json.JSONDecodeError:
                args = None
            calls.append((c["id"], c["function"]["name"], args))
        return msg.get("content") or "", calls, msg


def govern(hub, model, goal, turns=30, say=print):
    """Let an AI pursue a goal with the full tool set."""
    system = GUIDE + "\n\nWork on the goal on your own until it is reached or you have learned what stands in the way. Finish with a short report."
    messages = [{"role": "user", "text": f"Goal: {goal}"}]
    for i in range(turns):
        last = i == turns - 1
        text, calls, raw = model.turn(system, messages, TOOLS)
        messages.append({"role": "assistant", "raw": raw})
        if text:
            say(text)
        if not calls:
            break
        results = []
        for cid, name, args in calls:
            say(f"  > {name} {json.dumps(args)[:200]}")
            try:
                if args is None:
                    raise ValueError("the arguments were not valid JSON")
                r = hub.call(name, args)
                r = r if isinstance(r, str) else json.dumps(r)
            except Exception as e:
                r = f"Error: {e}"
            results.append((cid, r[:30000] + ("\nYou have used up your turns. Give your report next." if i >= turns - 2 else "")))
        messages.append({"role": "tools", "results": results})
        if last:
            break
    say(f"({model.tokens} tokens used)")
    return messages


def inhabit(hub, model, people=6, months=12, every=3, query="age>18", say=print):
    """Hand the decisions of a few citizens to an AI. The rest of society keeps its built-in behaviour.
    LLM answers are plausible, not validated: treat what these people do as exploration, not as data."""
    ids = [p["id"] for p in hub.call("find_people", {"query": query})][:people]
    if not ids:
        raise SystemExit("Nobody matches that query")
    log = []
    for m in range(0, months, every):
        news = hub.call("get_news", {})[-6:]
        for pid in ids:
            p = hub.call("get_person", {"id": pid})
            if not p["alive"]:
                continue
            p["life"] = p["life"][-10:]
            system = ("You are one person in a simulated society. Decide as this person would, given their traits, money, health, relations and history, "
                      "not as a wise adviser would. Most people change little most of the time. Answer with JSON only: "
                      '{"thought": "one or two sentences in first person", "action": "none or an action name", "arg": "text"}. Actions: '
                      + "; ".join(f"{k}: {v}" for k, v in ACTIONS.items()))
            text, _, _ = model.turn(system, [{"role": "user", "text": f"You: {json.dumps(p)}\nIn the news: {json.dumps([n['text'] for n in news])}"}])
            try:
                d = json.loads(text[text.index("{"):text.rindex("}") + 1])
            except ValueError:
                say(f"{p['name']}: no usable answer")
                continue
            result = ""
            if d.get("action") in ACTIONS:
                result = hub.call("act_as_person", {"id": pid, "action": d["action"], "arg": str(d.get("arg") or "")})["result"]
            say(f"{p['name']}, {p['age']}: {d.get('thought', '')}" + (f"  [{d['action']} {d.get('arg') or ''}: {result}]" if result else ""))
            log.append({"month": m, "person": pid, **{k: d.get(k) for k in ("thought", "action", "arg")}, "result": result})
        hub.call("advance", {"months": every})
    say(f"({model.tokens} tokens used)")
    return log
