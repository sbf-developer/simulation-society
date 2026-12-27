// Two ways to reach a society: the local server (shared with AI agents) or the engine inside the browser.
export async function connect() {
  if (/^(localhost|127\.0\.0\.1)$/.test(location.hostname)) {
    try { const r = await fetch('/api/ping'); if (r.ok && (await r.json()).app === 'simulation-society') return new Server(); } catch { }
  }
  const b = new Local(); await b.start(); return b;
}
class Server {
  live = true;
  async get(u) { const r = await fetch(u); const j = await r.json(); if (!r.ok) throw Error(j.error); return j; }
  async tool(name, args = {}) { const r = await fetch('/api/tool', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ name, args }) }); const j = await r.json(); if (!r.ok) throw Error(j.error); return j.result; }
  ping() { return this.get('/api/ping'); }
  view(what, arg = '', twin = false) { return this.get(`/api/view?what=${what}&arg=${encodeURIComponent(arg)}${twin ? '&twin=1' : ''}`); }
  async buffer(what) { const r = await fetch('/api/buffer?what=' + what); return new Float32Array(await r.arrayBuffer()); }
  step(days) { return this.tool('advance', { days }); }
  set(name, value) { return this.tool('set_policy', { levers: { [name]: value } }); }
  event(name, magnitude, town) { return this.tool('trigger_event', town ? { name, magnitude, town: town.name } : { name, magnitude }); }
  async act(id, action, arg = '') { return (await this.tool('act_as_person', { id, action, arg: String(arg) })).result; }
  twin(on) { return this.tool(on ? 'start_comparison' : 'stop_comparison'); }
  create({ profile, population, seed, ...settings }) { return this.tool('new_world', { name: 'main', profile, population, seed, settings }); }
}
class Local {
  live = false; n = 0; wait = new Map();
  async start() {
    this.w = new Worker(new URL('./worker.js', import.meta.url));
    this.w.onmessage = e => { const { id, r, error } = e.data, p = this.wait.get(id); this.wait.delete(id); error ? p[1](Error(error)) : p[0](r); };
    this.w.onerror = e => { for (const p of this.wait.values()) p[1](Error(e.message || 'The engine could not start')); };
    const r = await fetch(new URL('./engine.wasm', import.meta.url)); if (!r.ok) throw Error('The engine file did not load');
    await this.call('init', { bytes: await r.arrayBuffer() });
  }
  call(op, args) { const id = ++this.n; return new Promise((a, b) => { this.wait.set(id, [a, b]); this.w.postMessage({ id, op, args }); }); }
  view(what, arg = '', twin = false) { return this.call('view', { what, arg, twin }); }
  buffer(what) { return this.call('buffer', { what }); }
  step(days) { return this.call('step', { days }); }
  set(name, value) { return this.call('set', { name, value }); }
  event(name, magnitude, town) { return this.call('event', { name, magnitude, town: town ? town.index : -1 }); }
  act(id, action, arg) { return this.call('act', { id, action, arg }); }
  twin(on) { return this.call('twin', { on }); }
  create(cfg) { return this.call('create', { cfg }); }
}
