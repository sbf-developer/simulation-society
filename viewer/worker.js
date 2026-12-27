// Runs the engine as WebAssembly in a background thread, so the picture never waits for the arithmetic.
let ex, world = 0, twin = 0;
const enc = new TextEncoder(), dec = new TextDecoder();
const wasi = new Proxy({}, { get: (_, k) => () => { if (k === 'proc_exit') throw Error('engine stopped'); return String(k).startsWith('fd_') ? 8 : 0; } });
function str(s, f) { const b = enc.encode(s + '\0'), p = ex.soc_alloc(b.length); new Uint8Array(ex.memory.buffer).set(b, p); try { return f(p); } finally { ex.soc_dealloc(p); } }
function read(p) { const u = new Uint8Array(ex.memory.buffer); let e = p; while (u[e]) e++; return dec.decode(u.slice(p, e)); }
const dropTwin = () => { if (twin) ex.soc_free(twin); twin = 0; };
const ops = {
  async init({ bytes }) { const m = await WebAssembly.instantiate(bytes, { wasi_snapshot_preview1: wasi }); ex = m.instance.exports; ex._initialize?.(); },
  create({ cfg }) { dropTwin(); if (world) ex.soc_free(world); const c = Object.entries(cfg).map(([k, v]) => `${k}=${v}`).join(';'); world = str(c, p => ex.soc_new(p, 12)); },
  step({ days }) { ex.soc_step(world, days); if (twin) ex.soc_step(twin, days); },
  set({ name, value }) { return str(name, p => ex.soc_set(world, p, value)); },
  event({ name, magnitude = 1, town = -1 }) { return str(name, p => ex.soc_event(world, p, magnitude, town)); },
  act({ id, action, arg = '' }) { return str(action, a => str(String(arg), b => read(ex.soc_act(world, id, a, b)))); },
  twin({ on }) { dropTwin(); if (on) twin = ex.soc_clone(world); },
  view({ what, arg = '', twin: t }) { const w = t ? twin : world; if (!w) return null; return JSON.parse(str(what, a => str(String(arg), b => read(ex.soc_json(w, a, b))))); },
  buffer({ what }) { return str(what, p => { const n = ex.soc_buflen(world, p); return new Float32Array(ex.memory.buffer, ex.soc_bufptr(world), n).slice(); }); },
};
onmessage = async e => {
  const { id, op, args } = e.data;
  try { const r = await ops[op](args || {}); postMessage({ id, r }, r instanceof Float32Array ? [r.buffer] : []); }
  catch (err) { postMessage({ id, error: String(err.message || err) }); }
};
