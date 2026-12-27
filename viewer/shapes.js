// Every model in the world is built here from simple solids: buildings, people, trees, cars, boats.
import * as THREE from './vendor/three.module.min.js';
const C = h => new THREE.Color(h);

export class Build {
  constructor() { this.p = []; this.n = []; this.c = []; this.k = []; }
  // kind: 0 plain, 1 wall with windows, 2 glass wall, 3 lamp (glows at night)
  add(g, color, kind = 0) {
    g = g.index ? g.toNonIndexed() : g; const c = C(color), n = g.attributes.position.count;
    this.p.push(...g.attributes.position.array); this.n.push(...g.attributes.normal.array);
    for (let i = 0; i < n; i++) { this.c.push(c.r, c.g, c.b); this.k.push(kind); } return this;
  }
  box(w, h, d, x, y, z, color, kind = 0, ry = 0) { const g = new THREE.BoxGeometry(w, h, d); if (ry) g.rotateY(ry); g.translate(x, y + h / 2, z); return this.add(g, color, kind); }
  cyl(r1, r2, h, x, y, z, color, seg = 10, kind = 0) { const g = new THREE.CylinderGeometry(r1, r2, h, seg); g.translate(x, y + h / 2, z); return this.add(g, color, kind); }
  ball(r, x, y, z, color, sy = 1, det = 1) { const g = new THREE.IcosahedronGeometry(r, det); g.scale(1, sy, 1); g.translate(x, y, z); return this.add(g, color); }
  gable(w, h, d, x, y, z, color, over = .5, along = 'x') { // roof whose ridge runs along x or z
    const W = w / 2 + over, D = d / 2 + over, a = along === 'x';
    const v = a ? [[-W, 0, D], [W, 0, D], [W, h, 0], [-W, h, 0], [W, 0, -D], [-W, 0, -D]] : [[W, 0, D], [W, 0, -D], [0, h, -D], [0, h, D], [-W, 0, -D], [-W, 0, D]];
    const q = [[0, 1, 2], [0, 2, 3], [4, 5, 3], [4, 3, 2], a ? [1, 4, 2] : [0, 3, 5], a ? [5, 0, 3] : [1, 4, 2]], pos = [];
    for (const t of q) for (const i of t) pos.push(v[i][0] + x, v[i][1] + y, v[i][2] + z);
    const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3)); g.computeVertexNormals(); return this.add(g, color);
  }
  done() {
    const g = new THREE.BufferGeometry();
    g.setAttribute('position', new THREE.Float32BufferAttribute(this.p, 3)); g.setAttribute('normal', new THREE.Float32BufferAttribute(this.n, 3));
    g.setAttribute('color', new THREE.Float32BufferAttribute(this.c, 3)); g.setAttribute('kind', new THREE.Float32BufferAttribute(this.k, 1)); return g;
  }
}
const B = () => new Build();
const plot = (b, color = '#8a9a6a', w = 21, d = 20) => b.box(w, .12, d, 0, 0, 0, color);

export function buildings() {
  const m = {};
  const house = (roof, wall, two, wing) => { const b = plot(B(), '#7f9a5c'); const h = two ? 5.6 : 3.1;
    b.box(9, h, 7.4, -1, .1, 0, wall, 1).gable(9, 2.9, 7.4, -1, h + .1, 0, roof); if (wing) b.box(5, 3, 5.2, 5.2, .1, 1, wall, 1).gable(5, 1.9, 5.2, 5.2, 3.1, 1, roof, .4, 'z');
    b.box(.9, 2.4, .9, -3.6, h + 1.2, -1.2, '#8c5a48').box(1.2, 2.1, .16, -1, .1, 3.72, '#5b4030').box(1.6, .14, 6.4, -1, .02, 6.8, '#b8b2a6').box(20.6, .8, .18, 0, .1, -9.8, '#a88f70').box(.18, .8, 19.6, -10.3, .1, 0, '#a88f70');
    b.cyl(.16, .22, 1.6, 7.4, 0, -5.6, '#6b4f38', 6).ball(1.7, 7.4, 2.9, -5.6, '#5d8a45'); if (!wing) b.box(3.4, 2.5, 5, 6.9, .1, 1.2, '#d9d4c9').box(3.8, .25, 5.4, 6.9, 2.6, 1.2, roof); return b.done(); };
  m.house0 = house('#a5523d', '#efe6d6', true, false); m.house1 = house('#5f6670', '#e6e9e8', false, true); m.house2 = house('#8a5a3c', '#e2c9a6', true, true);
  { const b = plot(B(), '#a9a79c'); b.box(17, 1, 12.6, 0, .1, -1, '#d8c3ab', 1); for (let i = -2; i <= 2; i++) b.box(2.2, .06, 1.1, i * 3.4, .62, 5.8, '#c9cbc8').box(2.2, .3, .07, i * 3.4, .66, 6.3, '#6e7a80'); m.apart = b.done(); } // scaled by floors
  { const b = B(); b.box(17.4, .5, 13, 0, 0, -1, '#77706a').box(3, 1.6, 3, -4, .5, -2, '#9b958c').box(1.6, .9, 1.6, 4, .5, 0, '#b4b8b8').cyl(.06, .06, 3, 5.5, .5, -3, '#888', 5); m.apartTop = b.done(); }
  { const b = plot(B(), '#b9b2a6'); b.box(18, 4.4, 13, 0, .1, -1.5, '#e8ddcb', 1).box(18.4, .6, 13.4, 0, 4.5, -1.5, '#6a625b').box(17, 2.6, .2, 0, .4, 5.1, '#8fb4c0', 2); for (let i = 0; i < 6; i++) b.box(2.9, .16, 1.7, -7.4 + i * 2.95, 3.1, 5.9, i % 2 ? '#f3efe6' : '#c8553d'); b.box(6, 1, .3, 0, 4.7, 5.2, '#c8553d', 3).box(2, .5, 1, -6, .1, 7.6, '#8a6a4a').box(2, .5, 1, 5, .1, 7.6, '#8a6a4a'); m.shop = b.done(); }
  { const b = plot(B(), '#b4b6b4'); b.box(15, 1, 13, 0, .1, -1, '#9fc0cc', 2); m.office = b.done(); const t = B(); t.box(15.4, .5, 13.4, 0, 0, -1, '#e4e6e4').box(5, 1.8, 4, 2, .5, -2, '#c0c4c4').cyl(.08, .08, 5, -5, .5, -4, '#777', 5); m.officeTop = t.done(); }
  { const b = plot(B(), '#9a968e', 21.6, 22); b.box(19, 6, 15, 0, .1, -2, '#b9aea0', 1); for (let i = 0; i < 4; i++) { const g = new THREE.BufferGeometry(), x = -9.5 + i * 4.75, a = [[x, 0, 5.5], [x + 4.75, 0, 5.5], [x, 2.6, 5.5], [x, 0, -9.5], [x + 4.75, 0, -9.5], [x, 2.6, -9.5]], q = [[0, 1, 2], [4, 3, 5], [1, 4, 5], [1, 5, 2], [3, 0, 2], [3, 2, 5]]; g.setAttribute('position', new THREE.Float32BufferAttribute(q.flat().flatMap(k => [a[k][0], a[k][1] + 6.1, a[k][2]]), 3)); g.computeVertexNormals(); b.add(g, '#7d8488'); }
    b.cyl(.8, 1.2, 16, 7.5, 0, -8, '#a35f4a', 10).cyl(.84, .84, 1, 7.5, 14.4, -8, '#eee', 10).box(4, 3.6, .3, -4, .1, 5.6, '#4d565a').box(2.4, 1.6, 2, 5, .1, 7.6, '#c9793f').box(2.4, 1.4, 2, 7.6, .1, 7.2, '#4f7d8c'); m.factory = b.done(); }
  { const b = plot(B(), '#a88d68', 21.6, 22); b.box(8, 3, 6, -5, .1, -6, '#d9a441', 0).box(8.3, .3, 6.3, -5, 3.1, -6, '#8a6a2a'); for (let i = 0; i < 3; i++)for (let j = 0; j < 3; j++) b.box(.4, 7, .4, 1 + i * 4, .1, -6 + j * 4, '#a9a9a4'); b.box(9.4, .35, 9.4, 5, 3.6, -2, '#bdbcb5').box(9.4, .35, 9.4, 5, 7, -2, '#bdbcb5').box(1.1, 20, 1.1, -1.5, .1, 5, '#e3b02b').box(18, .8, .8, 3, 19, 5, '#e3b02b').box(5, 1.2, 1.2, -6, 18.6, 5, '#777').box(.08, 9, .08, 9, 10, 5, '#333').box(4, 1, 2, -6, .1, 6, '#b7835a').box(3, 1.4, 2, -6, 1.1, 6, '#9c9c98'); m.yard = b.done(); }
  { const b = B(); b.box(34, .15, 26, 0, 0, 0, '#a08d66').box(11, 5, 17, -7, .1, -1, '#a63f34', 0).gable(11, 3.6, 17, -7, 5.1, -1, '#6b6660', .6, 'z').box(3.4, 3.6, .2, -7, .1, 7.6, '#f1ece2').cyl(2.3, 2.3, 9, 2, .1, -7, '#cfd3d3', 14).ball(2.3, 2, 9.1, -7, '#b9bfc0', .6).cyl(2.3, 2.3, 7, 7, .1, -7, '#cfd3d3', 14).ball(2.3, 7, 7.1, -7, '#b9bfc0', .6).box(8, 3.2, 7, 9, .1, 5, '#efe6d6', 1).gable(8, 2.6, 7, 9, 3.3, 5, '#8a5a3c').box(2.2, 1.5, 3.4, 0, .5, 7, '#3f7d4a').box(1.7, 1.2, 1.5, 0, 2, 6.4, '#2f5d38').cyl(.8, .8, .5, 0, .2, 9, '#222', 8); m.farm = b.done(); }
  { const b = B(); b.box(36, .15, 32, 0, 0, 0, '#8d8172').cyl(1, 9, 5, 9, .1, 6, '#6f675d', 12).cyl(1, 7, 4, -1, .1, 10, '#7c7265', 12).box(9, 5, 9, -9, .1, -7, '#9a958c', 1).box(9.4, .5, 9.4, -9, 5.1, -7, '#5e5a55'); for (const [x, z] of [[-2, -3], [2, -3], [-2, 1], [2, 1]]) b.box(.6, 15, .6, x + 2, 0, z - 4, '#b06a3b'); b.box(5.4, .8, 5.4, 2, 14.6, -5, '#b06a3b').cyl(2, 2, .6, 2, 15.6, -5, '#555', 14).box(14, .8, 1.6, 8, 5, -4, '#777b7c', 0, .35); m.mine = b.done(); }
  { const b = B(); b.box(46, .15, 34, 0, 0, 0, '#9d9a92'); const pts = []; for (let i = 0; i <= 8; i++) { const y = i / 8; pts.push(new THREE.Vector2(5.2 + 3.4 * (y - .72) ** 2 * 3.4, y * 21)); } for (const x of [-13, 3]) { b.add(new THREE.LatheGeometry(pts, 20).translate(x, .1, -4), '#d9d7d0'); } b.box(17, 9, 10, 12, .1, 9, '#a9b2b4', 1).box(17.4, .5, 10.4, 12, 9.1, 9, '#5f676a').cyl(1, 1.4, 26, 19, .1, -8, '#c9c4ba', 12).cyl(1.05, 1.05, 2, 19, 22, -8, '#c0392b', 12).cyl(4, 4, 4, -14, .1, 11, '#e4e2db', 16).cyl(4, 4, 4, -4, .1, 11, '#e4e2db', 16); m.power = b.done(); }
  { const b = plot(B(), '#c4c8c4', 22, 26); b.box(18, 14, 9, 0, .1, -6, '#f2f3f1', 1).box(8, 8, 9, -5, .1, 3, '#e6eaea', 1).box(18.4, .5, 9.4, 0, 14.1, -6, '#b9c0c0').box(4, 1.1, .3, 5, 10.5, -1.4, '#d8342b', 3).box(1.1, 4, .3, 5, 9.05, -1.4, '#d8342b', 3).cyl(3.4, 3.4, .2, -4, 14.6, -6, '#8a9294', 18).box(2, 2, 4.6, 5, .2, 5, '#fafafa').box(2.05, .4, 4.65, 5, 1, 5, '#d8342b'); m.hospital = b.done(); }
  { const b = plot(B(), '#b79f78', 22, 26); b.box(18, 6.6, 8, 0, .1, -6, '#c9805c', 1).gable(18, 3, 8, 0, 6.7, -6, '#5f6670').box(4, 9.5, 4, 0, .1, -1.6, '#d9a07a', 1).gable(4, 2.6, 4, 0, 9.6, -1.6, '#5f6670', .4, 'z').cyl(.08, .08, 7, -7, .1, 5, '#ddd', 5).box(1.8, 1.1, .06, -6, 5.9, 5, '#2f6db5').box(7, .05, 9, 5.4, .13, 5, '#6b8f5a').cyl(.1, .1, 2.4, 2, .1, 6, '#c33', 5).cyl(.1, .1, 2.4, 2, .1, 9, '#c33', 5).box(.15, .15, 3.2, 2, 2.4, 7.5, '#c33'); m.school = b.done(); }
  { const b = plot(B(), '#aeb1b3'); b.box(16, 7, 11, 0, .1, -2, '#c7ccd3', 1).box(16.4, .5, 11.4, 0, 7.1, -2, '#39485c').box(16.05, .9, 11.05, 0, 3.2, -2, '#2c4a7c').box(5, .8, .3, 0, 5.9, 3.7, '#4d8ff0', 3); for (const x of [-5, 0]) b.box(2, .9, 4, x, .3, 7, '#f4f5f6').box(1.7, .7, 2, x, 1.2, 6.8, '#27333f').box(1.4, .18, .4, x, 1.9, 6.8, '#3b7bf0', 3); m.police = b.done(); }
  { const b = plot(B(), '#c9c3b4', 22, 24); b.box(18, 1.2, 14, 0, .1, -3, '#d8d1c0').box(16, 9, 11, 0, 1.3, -4, '#ece4d2', 1); for (let i = 0; i < 6; i++) b.cyl(.5, .6, 7.6, -6.5 + i * 2.6, 1.3, 2.9, '#f6f0e2', 10); b.box(16.4, 1.2, 3.2, 0, 8.9, 2.6, '#ece4d2').gable(16.4, 2.4, 3.4, 0, 10.1, 2.6, '#dcd2bb', .2, 'z').cyl(3.6, 3.9, 2.4, 0, 10.3, -4, '#ece4d2', 18); b.ball(3.7, 0, 12.7, -4, '#5f9a86', .95, 2).cyl(.1, .1, 4, 0, 16, -4, '#caa53d', 6); m.hall = b.done(); }
  { const b = B(); b.box(52, .15, 40, 0, 0, 0, '#9c9a93'); for (const [w, d, x, z] of [[52, 1, 0, -20], [52, 1, 0, 20], [1, 40, -26, 0], [1, 40, 26, 0]]) b.box(w, 5, d, x, 0, z, '#c9c4b8'); for (const x of [-26, 26]) for (const z of [-20, 20]) b.cyl(1.6, 1.8, 8, x, 0, z, '#b5afa2', 8).cyl(2.2, 1.7, 2, x, 8, z, '#5a6a70', 8, 3); b.box(30, 8, 9, -4, .1, -10, '#b9b2a4', 1).box(9, 8, 18, 14, .1, 1, '#b9b2a4', 1).box(30.4, .4, 9.4, -4, 8.1, -10, '#77716a').box(9.4, .4, 18.4, 14, 8.1, 1, '#77716a'); m.prison = b.done(); }
  { const b = B(); b.box(16, 3, 74, 0, -2, 0, '#a9a294').box(26, 3, 14, 18, -2, -26, '#a9a294'); for (let i = 0; i < 9; i++) b.box(2.6, 2.6, 6, -4 + (i % 3) * 3.2, 1 + Math.floor(i / 6) * 2.6, 20 - (i % 2) * 8, ['#c0503c', '#3f7d9b', '#d9a441', '#5b8a5a'][i % 4]); b.box(.8, 16, .8, -5, 1, -8, '#d2642f').box(.8, 16, .8, 5, 1, -8, '#d2642f').box(1, 1, 30, 0, 17, -2, '#d2642f').box(11, 1, 1, 0, 16.4, -8, '#d2642f').cyl(1.6, 2.2, 13, 26, 1, -28, '#f3f0e8', 12).cyl(1.8, 1.8, 2, 26, 14, -28, '#ffe9a8', 12, 3).cyl(0, 2.2, 2, 26, 16, -28, '#b53a2e', 12).box(9, 5, 7, 16, 1, -27, '#c8b79a', 1).gable(9, 2.6, 7, 16, 6, -27, '#6a625b'); m.port = b.done(); }
  { const b = plot(B(), '#6d9a50', 21.6, 22); b.cyl(4.6, 4.6, .1, -3, .1, -3, '#6fb0c4', 18).box(1.8, .06, 21, 6, .12, 0, '#cfc3a4').box(2.2, .5, .7, 3.6, .15, 4, '#8a6a4a').box(2.2, .5, .7, 3.6, .15, -7, '#8a6a4a'); for (const [x, z, s] of [[-8, 6, 1.2], [-7, -9, 1], [9, 7, 1.1], [9, -6, .9], [-1, 8, 1]]) b.cyl(.2 * s, .3 * s, 2.4 * s, x, 0, z, '#6b4f38', 6).ball(2.3 * s, x, 3.9 * s, z, '#5a8f44', 1.05); m.park = b.done(); }
  { const b = B(); b.box(94, .14, 40, 0, .02, 0, '#cbbfa8'); b.box(94, .02, 1, 0, .16, 10, '#b3a68d').box(94, .02, 1, 0, .16, -10, '#b3a68d').cyl(6, 6.4, 1, 0, .1, 0, '#e2dac8', 24).cyl(5.4, 5.4, .1, 0, 1.02, 0, '#7fc0d2', 24).cyl(.9, 1.3, 3, 0, 1, 0, '#e2dac8', 12).ball(1, 0, 4.9, 0, '#5f9a86', 1.7).cyl(1.8, .6, .4, 0, 3.7, 0, '#e2dac8', 14); for (const x of [-34, -22, 22, 34]) for (const z of [-14, 14]) b.cyl(.25, .3, 3, x, 0, z, '#6b4f38', 6).ball(2.4, x, 4.4, z, '#6a9c4c').box(3, .5, 1, x + 5, .1, z, '#8a6a4a'); for (const x of [-12, 12]) for (const z of [-13, 13]) b.cyl(.08, .1, 4.4, x, .1, z, '#3b4246', 6).ball(.42, x, 4.7, z, '#fff0bf'); m.plaza = b.done(); }
  { const b = B(); b.cyl(.7, 1.6, 44, 0, 0, 0, '#f3f4f2', 12).box(2, 2, 5, 0, 43.6, .6, '#e8eae8'); m.mast = b.done(); const r = B(); for (let i = 0; i < 3; i++) { const g = new THREE.BoxGeometry(1.5, 21, .3); g.translate(0, 11, 0); g.rotateZ(i * 2.0944); r.add(g, '#fafafa'); } r.ball(1.1, 0, 0, 0, '#dfe2e0'); m.rotor = r.done(); }
  return m;
}
export function trees() {
  const a = B(); a.cyl(.25, .42, 2.6, 0, 0, 0, '#6a5038', 4).ball(2.6, 0, 4.6, 0, '#5c8c42', 1.05, 0).ball(1.7, .3, 6.9, -.6, '#639346', 1, 0).ball(2.0, 1.2, 5.8, .5, '#6b9c4c', 1, 0).ball(1.8, -1.2, 5.4, -.7, '#527f3c', 1, 0);
  const c = B(); c.cyl(.22, .36, 2, 0, 0, 0, '#5d4530', 5); for (const [r, h, y] of [[2.5, 3.6, 1.5], [2, 3.3, 3.6], [1.35, 3, 5.6]]) c.cyl(0, r, h, 0, y, 0, y > 5 ? '#4f8054' : '#3f6d47', 6);
  return [a.done(), c.done()];
}
export function car() { const b = B(); b.box(1.9, .75, 4.3, 0, .4, 0, '#ffffff').box(1.65, .62, 2.2, 0, 1.15, -.2, '#33424c'); for (const x of [-.85, .85]) for (const z of [-1.35, 1.35]) b.box(.3, .66, .7, x, 0, z, '#1d1f21'); b.box(.4, .2, .1, -.6, .7, 2.16, '#fff3c4', 3).box(.4, .2, .1, .6, .7, 2.16, '#fff3c4', 3); return b.done(); }
export function boat() { const b = B(); b.box(7, 3, 26, 0, -1, 0, '#8c3b32').box(6.6, .3, 25, 0, 2, 0, '#c9c2b2').box(6, 5.4, 5, 0, 2.2, -9, '#f0eee6', 1).cyl(.7, .8, 2.6, 0, 7.6, -9.4, '#c0503c', 10); ['#3f7d9b', '#d9a441', '#c0503c', '#5b8a5a', '#8a8f92', '#c9793f'].forEach((c, i) => b.box(2.7, 2.6, 6, i % 2 ? 1.5 : -1.5, 2.3 + (i > 3 ? 2.6 : 0), 8 - (i % 4 >> 1) * 6.6, c)); return b.done(); }

// A person: about 170 triangles. `part` tells the shader which limb a vertex belongs to.
export function person() {
  const P = [], N = [], K = [], Q = [];
  const put = (g, part, tone) => { g = g.index ? g.toNonIndexed() : g; P.push(...g.attributes.position.array); N.push(...g.attributes.normal.array); for (let i = 0; i < g.attributes.position.count; i++) { K.push(part); Q.push(tone); } };
  const bx = (w, h, d, x, y, z) => new THREE.BoxGeometry(w, h, d).translate(x, y, z), taper = (a, b, h, x, y, z, s = 7) => new THREE.CylinderGeometry(a, b, h, s).translate(x, y, z);
  // tone: 0 skin, 1 top, 2 trousers, 3 hair, 4 shoes, 5 sign
  // drawn from far away too: body, legs and hair come first, so that distant people can skip the rest
  put(taper(.21, .165, .56, 0, 1.17, 0, 6).scale(1.12, 1, .74), 0, 1); put(taper(.17, .175, .2, 0, .84, 0, 6).scale(1.1, 1, .8), 0, 2); put(new THREE.IcosahedronGeometry(.142, 0).scale(.95, .85, 1).translate(0, 1.695, -.022), 0, 3);
  for (const s of [-1, 1]) put(taper(.085, .062, .78, s * .1, .44, 0, 5), s < 0 ? 1 : 2, 2); const far = P.length / 3;
  put(taper(.05, .06, .1, 0, 1.48, 0, 6), 0, 0); put(new THREE.IcosahedronGeometry(.125, 1).scale(.9, 1.12, .98).translate(0, 1.63, .01), 0, 0);
  for (const s of [-1, 1]) { put(bx(.1, .08, .24, s * .1, .04, .05), s < 0 ? 1 : 2, 4); put(taper(.055, .042, .56, s * .275, 1.13, 0, 5), s < 0 ? 3 : 4, 1); put(new THREE.IcosahedronGeometry(.05, 0).translate(s * .275, .82, 0), s < 0 ? 3 : 4, 0); }
  put(bx(.05, 1.1, .05, .275, 1.7, .12), 5, 2); put(bx(.95, .6, .04, .275, 2.45, .14), 5, 5);
  const g = new THREE.InstancedBufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(P, 3)); g.setAttribute('normal', new THREE.Float32BufferAttribute(N, 3)); g.setAttribute('part', new THREE.Float32BufferAttribute(K, 1)); g.setAttribute('tone', new THREE.Float32BufferAttribute(Q, 1)); g.userData = { far, near: P.length / 3 }; return g;
}
