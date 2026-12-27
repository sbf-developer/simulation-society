// The 3D world: turns the engine's buffers into terrain, towns and people, and moves them on the graphics card.
import * as THREE from './vendor/three.module.min.js';
import * as Shapes from './shapes.js';

const G = 128, CELL = 40, HALF = G * CELL / 2, PS = 18, BS = 12, DAY = 240; // one day of daylight lasts DAY seconds
const WALK = 8.5, HOUR = DAY / 24;
const T = { HOUSE: 0, APART: 1, FARM: 2, POWER: 3, MINE: 4, FACTORY: 5, YARD: 6, SHOP: 7, OFFICE: 8, HOSPITAL: 9, SCHOOL: 10, POLICE: 11, HALL: 12, PRISON: 13, PORT: 14, PARK: 15, PLAZA: 16 };
const clamp = (x, a, b) => Math.min(b, Math.max(a, x)), lerp = (a, b, t) => a + (b - a) * t;
const rnd = (a, b = 0) => { let x = Math.sin(a * 127.1 + b * 311.7) * 43758.5453; return x - Math.floor(x); };
const uni = { time: { value: 0 }, hour: { value: 9 }, night: { value: 0 }, over: { value: 0 }, big: { value: 1 }, hmap: { value: null }, sun: { value: new THREE.Vector3() }, sky: { value: new THREE.Color() } };
const HFUN = `uniform highp sampler2D hmap;
float hAt(vec2 p){vec2 f=clamp((p+${HALF.toFixed(1)})/${CELL.toFixed(1)}-.5,0.,${(G - 1.001).toFixed(3)});ivec2 i=ivec2(f);f-=vec2(i);
 float a=texelFetch(hmap,i,0).r,b=texelFetch(hmap,i+ivec2(1,0),0).r,c=texelFetch(hmap,i+ivec2(0,1),0).r,d=texelFetch(hmap,i+ivec2(1,1),0).r;return mix(mix(a,b,f.x),mix(c,d,f.x),f.y);}`;
const NOISE = `float h2(vec2 p){p=fract(p*vec2(123.34,456.21));p+=dot(p,p+45.32);return fract(p.x*p.y);}
float vn(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h2(i),h2(i+vec2(1,0)),f.x),mix(h2(i+vec2(0,1)),h2(i+vec2(1,1)),f.x),f.y);}`;

export class WorldView {
  constructor(canvas, labels) {
    this.canvas = canvas; this.labels = labels; this.hour = 9.2; this.freezeSun = false;
    const r = this.r = new THREE.WebGLRenderer({ canvas, antialias: true, powerPreference: 'high-performance' });
    r.shadowMap.enabled = true; r.shadowMap.type = THREE.PCFSoftShadowMap; r.toneMapping = THREE.ACESFilmicToneMapping; r.toneMappingExposure = 1.02;
    this.ratio = Math.min(devicePixelRatio || 1, 1.75);
    this.scene = new THREE.Scene(); this.scene.fog = new THREE.Fog(0xbcd3df, 1800, 7600);
    this.cam = new THREE.PerspectiveCamera(42, 1, 2, 16000);
    this.sun = new THREE.DirectionalLight(0xfff1d8, 3); this.sun.castShadow = true; this.sun.shadow.mapSize.set(2048, 2048); this.sun.shadow.bias = -.0006; this.sun.shadow.normalBias = .6;
    this.hemi = new THREE.HemisphereLight(0xcfe4f5, 0x8a8a68, 1.5); this.scene.add(this.sun, this.sun.target, this.hemi);
    this.shapes = Shapes.buildings(); this.meshes = {}; this.people = []; this.buildings = []; this.towns = [];
    this.t = new THREE.Vector3(); this.goal = { x: 0, z: 0, d: 900, yaw: .6, pitch: .72 }; this.now = { ...this.goal };
    this.makeSky(); this.makeWater(); this.matB = this.buildingMaterial(); this.makeRing(); this.controls(); this.resize();
    addEventListener('resize', () => this.resize()); new ResizeObserver(() => this.resize()).observe(canvas.parentElement);
    this.frames = 0; this.slow = 0; this.last = performance.now();
  }
  resize() { const e = this.canvas.parentElement, w = Math.max(1, e.clientWidth), h = Math.max(1, e.clientHeight); this.r.setPixelRatio(this.ratio); this.r.setSize(w, h, false); this.cam.aspect = w / h; this.cam.updateProjectionMatrix(); this.w = w; this.h = h; }

  // ---------- sky and water
  makeSky() {
    const m = new THREE.ShaderMaterial({ side: THREE.BackSide, depthWrite: false, fog: false, uniforms: { time: uni.time, night: uni.night, sun: uni.sun },
      vertexShader: 'varying vec3 d;void main(){d=position;vec4 p=projectionMatrix*mat4(mat3(modelViewMatrix))*vec4(position,1.);gl_Position=p.xyww;}',
      fragmentShader: `varying vec3 d;uniform float time,night;uniform vec3 sun;${NOISE}
      float fb(vec2 p){return vn(p)*.5+vn(p*2.1)*.27+vn(p*4.3)*.15+vn(p*9.)*.08;}
      void main(){vec3 v=normalize(d);float h=max(v.y,0.);float low=smoothstep(.35,.0,sun.y)*(1.-night);
       vec3 c=mix(vec3(.70,.83,.90),vec3(.16,.40,.72),pow(h,.55));c=mix(c,mix(vec3(.98,.62,.38),vec3(.36,.42,.66),pow(h,.5)),low*.75);
       c=mix(c,mix(vec3(.10,.14,.24),vec3(.02,.03,.08),pow(h,.6)),night);
       float s=max(dot(v,normalize(sun)),0.);c+=vec3(1.,.8,.5)*(pow(s,900.)*4.+pow(s,24.)*.22)*(1.-night);
       if(v.y>.02){vec2 p=v.xz/(v.y+.12)*1.4+time*.004;float k=smoothstep(.50,.78,fb(p));c=mix(c,mix(vec3(1.),vec3(.13,.16,.24),night),k*.75*smoothstep(.02,.2,v.y));
        c+=night*step(.9975,h2(floor(v.xz/(v.y+.3)*170.)))*(1.-k)*.7;}
       gl_FragColor=vec4(c,1.);
       #include <tonemapping_fragment>
       #include <colorspace_fragment>
      }` });
    this.sky = new THREE.Mesh(new THREE.SphereGeometry(10, 32, 20), m); this.sky.frustumCulled = false; this.sky.renderOrder = -10; this.scene.add(this.sky);
  }
  makeWater() {
    const m = new THREE.ShaderMaterial({ transparent: true, uniforms: { time: uni.time, night: uni.night, sun: uni.sun, hmap: uni.hmap, sky: uni.sky, fogN: { value: 1800 }, fogF: { value: 7600 } },
      vertexShader: 'varying vec3 w;void main(){vec4 p=modelMatrix*vec4(position,1.);w=p.xyz;gl_Position=projectionMatrix*viewMatrix*p;}',
      fragmentShader: `varying vec3 w;uniform float time,night,fogN,fogF;uniform vec3 sun,sky;${HFUN}${NOISE}
      float wv(vec2 p){return vn(p*.05+time*.05)*1.6+vn(p*.13-time*.09)*.8+vn(p*.37+time*.16)*.3;}
      void main(){vec3 v=normalize(cameraPosition-w);float dist=length(cameraPosition-w);float e=1.5;float a=wv(w.xz),b=wv(w.xz+vec2(e,0)),c=wv(w.xz+vec2(0,e));float f=1./(1.+dist*.0012);
       vec3 n=normalize(vec3((a-b)*.55*f,1.,(a-c)*.55*f));float inside=step(max(abs(w.x),abs(w.z)),${(HALF - 30).toFixed(1)});float dep=inside>.5?max(0.,-hAt(w.xz)):26.;
       vec3 deep=vec3(.02,.13,.21),sh=vec3(.10,.42,.46);vec3 col=mix(sh,deep,1.-exp(-dep*.16));float fr=.03+.97*pow(1.-max(dot(n,v),0.),5.);
       col=mix(col*(.35+.75*max(sun.y,0.)+.12),sky,clamp(fr,0.,.85));vec3 hv=normalize(v+normalize(sun));col+=vec3(1.,.9,.7)*pow(max(dot(n,hv),0.),220.)*1.6*(1.-night);
       float foam=smoothstep(1.5,.0,dep+.8*sin(time*.7+vn(w.xz*.06)*9.))*inside*vn(w.xz*.5+time*.2);col=mix(col,vec3(.93)*(1.-.75*night),foam*.7);
       col=mix(col,sky,smoothstep(fogN,fogF,dist));gl_FragColor=vec4(col,clamp(.55+dep*.12,.0,.97));
       #include <tonemapping_fragment>
       #include <colorspace_fragment>
      }` });
    const o = new THREE.Mesh(new THREE.PlaneGeometry(26000, 26000).rotateX(-Math.PI / 2), m); this.water = o; o.renderOrder = 2; this.scene.add(o);
  }

  // ---------- materials
  buildingMaterial() {
    const m = new THREE.MeshLambertMaterial({ vertexColors: true });
    m.onBeforeCompile = s => {
      Object.assign(s.uniforms, { night: uni.night, over: uni.over, uSky: uni.sky });
      s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\nattribute float kind;attribute vec4 aOver;varying float vK;varying vec4 vO;varying vec3 vW,vN2;varying vec2 vWin;flat varying float vS;')
        .replace('#include <project_vertex>', `#include <project_vertex>
        vK=kind;vO=aOver;vec4 wp=modelMatrix*instanceMatrix*vec4(transformed,1.);vW=wp.xyz;vN2=normalize(mat3(instanceMatrix)*objectNormal);vec3 sc=vec3(length(instanceMatrix[0].xyz),length(instanceMatrix[1].xyz),length(instanceMatrix[2].xyz));
        vec3 q=transformed*sc;vWin=vec2(abs(normal.x)>.5?q.z:q.x,q.y);vS=floor(fract(instanceMatrix[3].x*.137+instanceMatrix[3].z*.071)*97.)+dot(floor(normal*2.+.5),vec3(3.,0.,7.));`);
      s.fragmentShader = s.fragmentShader.replace('#include <common>', `#include <common>\nuniform float night,over;uniform vec3 uSky;varying float vK;flat varying float vS;varying vec4 vO;varying vec3 vW,vN2;varying vec2 vWin;${NOISE}`)
        .replace('#include <color_fragment>', `#include <color_fragment>
        float lit=0.;vec3 base=diffuseColor.rgb;
        if(vK>.5&&vK<2.5&&abs(vN2.y)<.4){bool glass=vK>1.5;vec2 cell=glass?vec2(1.5,3.):vec2(2.6,3.);vec2 g=vWin/cell;vec2 f=fract(g);float in_=glass?step(.06,f.x)*step(.12,f.y):step(.28,f.x)*step(f.x,.72)*step(.28,f.y)*step(f.y,.78);
          float rn=h2(floor(g)+vS);vec3 v=normalize(cameraPosition-vW);float fr=pow(1.-abs(dot(v,vN2)),2.);diffuseColor.rgb=mix(base,mix(vec3(.13,.19,.23),uSky,.25+.6*fr),in_*.92);
          lit=in_*step(glass?.62:.55,rn)*night;}
        if(vK>2.5)lit=night*1.2;
        diffuseColor.rgb=mix(diffuseColor.rgb,vO.rgb*(.55+.45*dot(base,vec3(.34))),over*vO.a);`)
        .replace('#include <emissivemap_fragment>', `#include <emissivemap_fragment>
        totalEmissiveRadiance+=lit*(vK>2.5?base*1.4:mix(vec3(1.,.55,.2),vec3(1.,.74,.42),fract(vS*.37))*.62)*(1.-over*.7);`);
    }; return m;
  }
  inst(key, geo, mat, n, shadow = true) {
    let m = this.meshes[key]; if (m && m.cap >= n) { m.count = n; return m; }
    if (m) { this.scene.remove(m); m.dispose(); }
    const cap = Math.ceil(n * 1.3) + 8; geo = geo.clone(); geo.setAttribute('aOver', new THREE.InstancedBufferAttribute(new Float32Array(cap * 4), 4));
    m = new THREE.InstancedMesh(geo, mat, cap); m.cap = cap; m.count = n; m.castShadow = shadow; m.receiveShadow = true; m.frustumCulled = false; m.userData.ids = []; this.scene.add(m); return this.meshes[key] = m;
  }

  // ---------- terrain
  height(x, z) { const h = this.hgt; let fx = clamp((x + HALF) / CELL - .5, 0, G - 1.001), fz = clamp((z + HALF) / CELL - .5, 0, G - 1.001); const i = fx | 0, j = fz | 0; fx -= i; fz -= j; const a = h[j * G + i], b = h[j * G + i + 1], c = h[(j + 1) * G + i], d = h[(j + 1) * G + i + 1]; return a + (b - a) * fx + (c - a) * fz + (a - b - c + d) * fx * fz; }
  async load(be) {
    const [hgt, fert, river, roads, ore] = await Promise.all(['height', 'fertility', 'river', 'roads', 'ore'].map(x => be.buffer(x)));
    Object.assign(this, { hgt, fert, river, ore }); this.roads = []; for (let i = 0; i < roads.length;) { const n = roads[i++], r = []; for (let k = 0; k < n; k++) r.push([roads[i++], roads[i++]]); this.roads.push(r); }
    uni.hmap.value?.dispose(); const tx = new THREE.DataTexture(hgt, G, G, THREE.RedFormat, THREE.FloatType); tx.needsUpdate = true; uni.hmap.value = tx;
    this.towns = (await be.view('state')).towns; this.raw = this.roads; this.roads = []; await this.refresh(be, true); this.lay(); this.makeTerrain(); this.makeStreets(); this.makeLabels(); this.makeCars();
    const t = this.towns[0]; Object.assign(this.goal, { x: t.x, z: t.z + 40, d: Math.max(420, t.r * 2.3), yaw: .55, pitch: .66 }); this.now = { ...this.goal, d: this.goal.d * 1.9, pitch: 1 };
  }
  reach(t) { // how far out the town is built
    if (t.reach) return t.reach; let m = 90; for (const b of this.buildings) if (this.towns[b.town] === t && ![T.FARM, T.MINE, T.POWER, T.PORT, T.PRISON].includes(b.type)) { const d = Math.hypot(b.x - t.x, b.z - t.z); if (d < t.r + 90) m = Math.max(m, d); } return t.reach = m; }
  trim(r) { // country roads stop at the edge of a town and join its nearest street
    const inside = p => this.towns.find(t => Math.hypot(p[0] - t.x, p[1] - t.z) < this.reach(t) + 14); let a = 0, b = r.length - 1; while (a < b && inside(r[a])) a++; while (b > a && inside(r[b])) b--; const q = r.slice(a, b + 1), join = p => { const t = this.towns.reduce((m, t) => Math.hypot(p[0] - t.x, p[1] - t.z) - t.r < Math.hypot(p[0] - m.x, p[1] - m.z) - m.r ? t : m), z = t.z + Math.round((p[1] - t.z) / 56) * 56, w = Math.sqrt(Math.max(0, (this.reach(t) + 26) ** 2 - (z - t.z) ** 2)), x = t.x + Math.sign(p[0] - t.x) * w; if (w > 60 && Math.abs(p[0] - x) < 260) return [x - Math.sign(p[0] - t.x) * 8, z]; const ax = t.x + Math.round((p[0] - t.x) / 122) * 122, h = Math.sqrt(Math.max(0, (this.reach(t) + 26) ** 2 - (ax - t.x) ** 2)); return [ax, t.z + Math.sign(p[1] - t.z) * (h - 8)]; }; if (q.length < 2) return []; q.unshift(join(q[0])); q.push(join(q.at(-1))); return q; }
  makeTerrain() {
    if (this.terrain) { this.scene.remove(this.terrain); this.terrain.geometry.dispose(); this.paint.dispose(); }
    const n = 2 * G, g = new THREE.PlaneGeometry(G * CELL, G * CELL, n, n).rotateX(-Math.PI / 2), p = g.attributes.position; for (let i = 0; i < p.count; i++) p.setY(i, this.height(p.getX(i), p.getZ(i))); g.computeVertexNormals();
    const S = matchMedia('(pointer:coarse)').matches ? 2048 : 4096, c = document.createElement('canvas'); c.width = c.height = S; const x = c.getContext('2d'), k = S / (G * CELL), X = v => (v + HALF) * k; this.paintCtx = x;
    x.clearRect(0, 0, S, S); x.lineCap = x.lineJoin = 'round';
    // rivers
    x.strokeStyle = 'rgba(38,104,122,1)'; for (let j = 1; j < G - 1; j++) for (let i = 1; i < G - 1; i++) if (this.river[j * G + i] && this.hgt[j * G + i] < 150) for (const [a, b] of [[1, 0], [0, 1], [1, 1], [-1, 1]]) if (this.river[(j + b) * G + i + a]) { const cx = q => ((q + .5) * CELL + (rnd(q * 3.1, i + j) - .5) * 9) * k; x.lineWidth = 15 * k; x.beginPath(); x.moveTo((i + .5) * CELL * k, (j + .5) * CELL * k); x.lineTo((i + a + .5) * CELL * k, (j + b + .5) * CELL * k); x.stroke(); }
    // fields around farms
    for (const b of this.buildings) if (b.type === T.FARM) { x.save(); x.translate(X(b.x), X(b.z)); x.rotate(-b.rot + (rnd(b.id) - .5) * .5); const pal = ['#c9b25a', '#8fa748', '#b7a04a', '#6f9440', '#a88d55', '#d3bd6b'];
      for (let a = 0; a < 6; a++) { const w = (52 + rnd(b.id, a) * 26) * k, h = (44 + rnd(b.id, a + 9) * 22) * k, px = ((a % 3) - 1) * 68 * k - w / 2, pz = (a < 3 ? -1 : 1) * 42 * k - h / 2 + (a < 3 ? -4 : 8) * k; x.fillStyle = pal[(rnd(b.id, a + 3) * 6) | 0]; x.fillRect(px, pz, w, h); x.strokeStyle = 'rgba(70,60,25,.28)'; x.lineWidth = 1; x.beginPath(); for (let q = 0; q < h; q += 3.4 * k) { x.moveTo(px, pz + q); x.lineTo(px + w, pz + q); } x.stroke(); } x.restore(); }
    // town ground
    for (const t of this.towns) { const q = x.createRadialGradient(X(t.x), X(t.z), t.r * .5 * k, X(t.x), X(t.z), (t.r + 90) * k); q.addColorStop(0, 'rgba(104,126,66,.75)'); q.addColorStop(1, 'rgba(104,126,66,0)'); x.fillStyle = q; x.beginPath(); x.arc(X(t.x), X(t.z), (t.r + 90) * k, 0, 7); x.fill(); }
    const pt = this.paint = new THREE.CanvasTexture(c); pt.flipY = false; pt.colorSpace = THREE.SRGBColorSpace; pt.anisotropy = 8;
    const m = new THREE.MeshLambertMaterial(); m.onBeforeCompile = s => { s.uniforms.paint = { value: pt }; s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\nvarying vec3 vP,vNw;').replace('#include <begin_vertex>', '#include <begin_vertex>\nvP=position;vNw=normal;');
      s.fragmentShader = s.fragmentShader.replace('#include <common>', `#include <common>\nuniform sampler2D paint;varying vec3 vP,vNw;${NOISE}`).replace('#include <color_fragment>', `
       float n1=vn(vP.xz*.012),n2=vn(vP.xz*.09),n3=vn(vP.xz*.9);float sl=1.-normalize(vNw).y;vec3 gr=mix(vec3(.165,.235,.075),vec3(.27,.30,.105),n1*.7+n2*.45);gr=mix(gr,vec3(.33,.29,.14),smoothstep(.55,.95,n1*.6+n2*.5)*.5);
       vec3 rock=mix(vec3(.24,.225,.205),vec3(.36,.34,.31),n2);vec3 c=mix(gr,rock,smoothstep(.10,.30,sl+n2*.05));c=mix(c,rock*1.1,smoothstep(95.,170.,vP.y+n1*30.));c=mix(c,vec3(.86,.89,.92),smoothstep(185.,235.,vP.y+n2*36.-sl*70.));
       c=mix(c,vec3(.58,.50,.34),smoothstep(3.4,1.2,vP.y+n2*1.4));c*=.86+.28*n3*.6+.08*n2;vec4 pt=texture2D(paint,(vP.xz+${HALF.toFixed(1)})/${(G * CELL).toFixed(1)});if(pt.a>.01)c=mix(c,pt.rgb*(.86+.25*n3),pt.a*smoothstep(1.,2.4,vP.y+step(pt.r,.35)*9.));diffuseColor.rgb=c;`); };
    this.terrain = new THREE.Mesh(g, m); this.terrain.receiveShadow = true; this.scene.add(this.terrain);
  }
  ribbon(out, pts, w, lift, y) { // a strip that follows the ground
    let L = 0; const P = [], q = []; for (let i = 0; i + 1 < pts.length; i++) { const [ax, az] = pts[i], [bx, bz] = pts[i + 1], d = Math.hypot(bx - ax, bz - az), n = Math.max(1, Math.round(d / 14)); for (let k = 0; k < n + (i + 2 === pts.length ? 1 : 0); k++) P.push([lerp(ax, bx, k / n), lerp(az, bz, k / n)]); }
    for (let i = 0; i < P.length; i++) { const a = P[Math.max(0, i - 1)], b = P[Math.min(P.length - 1, i + 1)], dx = b[0] - a[0], dz = b[1] - a[1], l = Math.hypot(dx, dz) || 1, nx = -dz / l * w / 2, nz = dx / l * w / 2, h = y ?? Math.max(1.6, this.height(...P[i]), this.height(P[i][0] + nx, P[i][1] + nz), this.height(P[i][0] - nx, P[i][1] - nz)); if (i) L += Math.hypot(P[i][0] - P[i - 1][0], P[i][1] - P[i - 1][1]); q.push([P[i][0] + nx, h + lift, P[i][1] + nz, P[i][0] - nx, h + lift, P[i][1] - nz, L]); }
    for (let i = 0; i + 1 < q.length; i++) { const a = q[i], b = q[i + 1]; out.p.push(a[0], a[1], a[2], b[0], b[1], b[2], a[3], a[4], a[5], a[3], a[4], a[5], b[0], b[1], b[2], b[3], b[4], b[5]); out.u.push(0, a[6], 0, b[6], 1, a[6], 1, a[6], 0, b[6], 1, b[6]); for (let k = 0; k < 6; k++) out.w.push(w); }
  }
  lay() { for (const t of this.towns) t.reach = 0; this.roads = this.raw.map(r => this.trim(r)).filter(r => r.length > 1); this.builtN = this.buildings.length; }
  makeStreets() {
    if (this.streets) { this.scene.remove(this.streets); this.streets.geometry.dispose(); } const o = { p: [], u: [], w: [] };
    for (const t of this.towns) { const R = this.reach(t) + 26; for (let b = -Math.ceil(R / 56); b <= R / 56; b++) { const z = b * 56, h = Math.sqrt(Math.max(0, R * R - z * z)); if (h < 40) continue; const e = Math.ceil(h / 122) * 122; this.dry(o, t.x - e, t.z + z, t.x + e, t.z + z, 8.5, .10); } for (let a = -Math.ceil(R / 122); a <= R / 122; a++) { const x = a * 122, h = Math.sqrt(Math.max(0, R * R - x * x)); if (h < 30) continue; this.dry(o, t.x + x, t.z - h, t.x + x, t.z + h, 11, .13); } }
    for (const r of this.roads) this.ribbon(o, r, 9.5, .22);
    const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(o.p, 3)); g.setAttribute('uv', new THREE.Float32BufferAttribute(o.u, 2)); g.setAttribute('rw', new THREE.Float32BufferAttribute(o.w, 1)); g.setAttribute('normal', new THREE.Float32BufferAttribute(new Float32Array(o.p.length).map((_, i) => i % 3 === 1 ? 1 : 0), 3));
    const m = new THREE.MeshLambertMaterial({ polygonOffset: true, polygonOffsetFactor: -2, polygonOffsetUnits: -2, side: THREE.DoubleSide }); m.onBeforeCompile = s => { s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\nattribute float rw;varying vec3 vR;varying vec3 vP;').replace('#include <begin_vertex>', '#include <begin_vertex>\nvR=vec3(uv,rw);vP=position;'); s.fragmentShader = s.fragmentShader.replace('#include <common>', `#include <common>\nvarying vec3 vR,vP;${NOISE}`).replace('#include <color_fragment>', `float x=abs(vR.x-.5)*vR.z;float side=vR.z*.5-x;vec3 c=vec3(.085,.09,.095)*(.85+.4*vn(vP.xz*.7));if(side<1.5)c=vec3(.36,.345,.32)*(.9+.2*vn(vP.xz*1.4));if(x<.11&&fract(vR.y/7.)<.5)c=vec3(.7);diffuseColor.rgb=c;`); };
    this.streets = new THREE.Mesh(g, m); this.streets.receiveShadow = true; this.scene.add(this.streets);
  }
  dry(o, ax, az, bx, bz, w, lift) { const n = Math.max(1, Math.round(Math.hypot(bx - ax, bz - az) / 14)); let run = []; for (let i = 0; i <= n; i++) { const x = lerp(ax, bx, i / n), z = lerp(az, bz, i / n); if (this.height(x, z) > 1.2) run.push([x, z]); else { if (run.length > 1) this.ribbon(o, run, w, lift); run = []; } } if (run.length > 1) this.ribbon(o, run, w, lift); }
  makeLabels() { this.labels.replaceChildren(); this.tags = this.towns.map(t => { const e = document.createElement('div'); e.className = 'tag'; e.textContent = t.name; this.labels.append(e); return e; }); }

  // ---------- data from the engine
  async refresh(be, full) {
    const [pb, bb] = await Promise.all([be.buffer('people'), be.buffer('buildings')]);
    const B = []; for (let i = 0; i < bb.length; i += BS) B.push({ id: bb[i], type: bb[i + 1], town: bb[i + 2], x: bb[i + 3], z: bb[i + 4], rot: bb[i + 5], floors: bb[i + 6], occ: bb[i + 7], act: bb[i + 8], aux: bb[i + 9], vacant: bb[i + 10] > 0, cap: bb[i + 11] });
    this.buildings = B; this.pb = pb; this.pn = pb.length / PS; this.pub = this.towns.map((_, t) => B.filter(b => b.town === t && (b.type === T.PARK || b.type === T.PLAZA || (b.type === T.SHOP && !b.vacant)))); this.plaza = this.towns.map((_, t) => B.find(b => b.town === t && b.type === T.PLAZA)); this.prison = B.find(b => b.type === T.PRISON);
    this.placeBuildings(); this.placePeople(); const built = B.filter(b => b.type < 13).length; if (full || !this.forestAge || ++this.forestAge > 24 || (built !== this.built && this.forestAge > 4)) { this.forestAge = 1; this.built = built; this.placeTrees(await be.buffer('forest')); if (this.raw && this.terrain && B.length > this.builtN * 1.02) { this.lay(); this.makeStreets(); } } if (this.overlay) this.setOverlay(this.overlay);
  }
  yOf(b) { const t = this.towns[b.town]; if (b.type === T.PORT) return .6; return t && Math.hypot(b.x - t.x, b.z - t.z) < t.r + 60 ? Math.max(t.y, this.height(b.x, b.z)) : Math.max(1.5, this.height(b.x, b.z)); }
  placeBuildings() {
    const L = {}, put = (k, b, sy = 1, dy = 0, tint) => (L[k] ||= []).push([b, sy, dy, tint]);
    for (const b of this.buildings) { if (b.vacant && b.type >= 2 && b.type <= 8 && b.type !== T.SHOP && b.type !== T.OFFICE && b.type !== T.FACTORY) continue; const r = rnd(b.id, 5);
      switch (b.type) { case T.HOUSE: put('house' + (r * 3 | 0), b); break; case T.APART: { const h = 3 * Math.max(2, b.floors); put('apart', b, h); put('apartTop', b, 1, h); break; } case T.FARM: put('farm', b); break; case T.POWER: b.aux > .55 ? put('mast', b) : put('power', b); break; case T.MINE: put('mine', b); break; case T.FACTORY: put('factory', b); break; case T.YARD: put('yard', b); break; case T.SHOP: put('shop', b); break;
        case T.OFFICE: { const h = 3 * clamp(3 + Math.round(Math.sqrt(Math.max(1, b.occ)) * 1.9 + r * 3), 3, 22); put('office', b, h); put('officeTop', b, 1, h); break; } case T.HOSPITAL: put('hospital', b); break; case T.SCHOOL: put('school', b); break; case T.POLICE: put('police', b); break; case T.HALL: put('hall', b); break; case T.PRISON: put('prison', b); break; case T.PORT: put('port', b); break; case T.PARK: put('park', b); break; case T.PLAZA: put('plaza', b); } }
    const o = new THREE.Object3D(), col = new THREE.Color(); this.mills = [];
    for (const k of Object.keys(this.shapes)) { if (k === 'rotor') continue; const l = L[k] || []; if (!l.length && !this.meshes[k]) continue; const m = this.inst(k, this.shapes[k], this.matB, l.length); m.userData.ids = l.map(x => x[0].id);
      l.forEach(([b, sy, dy], i) => { o.position.set(b.x, this.yOf(b) + dy - (sy > 2 ? 0 : 0), b.z); o.rotation.set(0, b.rot, 0); o.scale.set(1, sy, 1); o.updateMatrix(); m.setMatrixAt(i, o.matrix); const h = rnd(b.id, 8), v = b.vacant ? .62 : .86 + h * .22; col.setRGB(v * (1 + (rnd(b.id, 1) - .5) * .12), v, v * (1 + (rnd(b.id, 2) - .5) * .14)); m.setColorAt(i, col); if (k === 'mast') this.mills.push(b); }); m.instanceMatrix.needsUpdate = true; if (m.instanceColor) m.instanceColor.needsUpdate = true; m.computeBoundingSphere(); }
    if (this.mills.length || this.meshes.rotor) this.inst('rotor', this.shapes.rotor, this.matB, this.mills.length);
    this.placeSmoke();
  }
  placeSmoke() {
    const src = []; for (const b of this.buildings) { if (b.vacant) continue; const c = Math.cos(b.rot), s = Math.sin(b.rot), at = (x, y, z, n, big) => { for (let i = 0; i < n; i++) src.push(b.x + x * c + z * s, this.yOf(b) + y, b.z - x * s + z * c, rnd(b.id, i) + i / n, big); }; if (b.type === T.FACTORY && b.occ > 0) at(7.5, 16, -8, 5, 1); if (b.type === T.POWER && b.aux <= .55) { at(-13, 21, -4, 7, 2.6); at(3, 21, -4, 7, 2.6); at(19, 26, -8, 5, 1.2); } if (b.type === T.HOUSE && rnd(b.id, 77) < .12) at(-3.6, 9, -1.2, 2, .35); }
    if (!this.smoke) { const m = new THREE.ShaderMaterial({ transparent: true, depthWrite: false, uniforms: { time: uni.time, night: uni.night, px: { value: 1 } }, vertexShader: 'attribute vec2 s;uniform float time,px;varying float a;void main(){float l=fract(s.x+time*.045);vec3 p=position+vec3(l*l*34.+sin(s.x*40.)*3.*l,l*42.,l*l*12.)*(.4+.35*s.y);a=(1.-l)*smoothstep(0.,.08,l)*.42;vec4 v=modelViewMatrix*vec4(p,1.);gl_Position=projectionMatrix*v;gl_PointSize=px*s.y*(3.+l*15.)/-v.z;}', fragmentShader: 'uniform float night;varying float a;void main(){float d=length(gl_PointCoord-.5);gl_FragColor=vec4(mix(vec3(.86),vec3(.16),night),a*smoothstep(.5,.1,d));}' }); this.smoke = new THREE.Points(new THREE.BufferGeometry(), m); this.smoke.frustumCulled = false; this.smoke.renderOrder = 5; this.scene.add(this.smoke); }
    const p = [], s = []; for (let i = 0; i < src.length; i += 5) { p.push(src[i], src[i + 1], src[i + 2]); s.push(src[i + 3], src[i + 4]); } const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(p, 3)); g.setAttribute('s', new THREE.Float32BufferAttribute(s, 2)); this.smoke.geometry.dispose(); this.smoke.geometry = g;
  }
  placeTrees(f) {
    const geo = this.treeGeo ||= Shapes.trees(), spots = [[], []], farms = this.buildings.filter(b => b.type === T.FARM || b.type === T.MINE || b.type === T.POWER || b.type === T.PRISON), blocked = new Set(); for (const b of farms) { const i = Math.floor((b.x + HALF) / CELL), j = Math.floor((b.z + HALF) / CELL), R = b.type === T.FARM ? 2 : 1; for (let a = -R; a <= R; a++) for (let q = -R; q <= R; q++) blocked.add((j + q) * G + i + a); }
    for (const r of this.roads) for (const [x, z] of r) blocked.add(Math.floor((z + HALF) / CELL) * G + Math.floor((x + HALF) / CELL)); let most = 7;
    for (let j = 0; j < G; j++) for (let i = 0; i < G; i++) { const c = j * G + i, h = this.hgt[c]; if (h < 2.5 || blocked.has(c) || this.river[c]) continue; const n = Math.round(f[c] * most + (rnd(c, 3) < .10 ? 1 : 0)); for (let k = 0; k < n; k++) { const x = (i + rnd(c, k * 2 + 11)) * CELL - HALF, z = (j + rnd(c, k * 2 + 12)) * CELL - HALF, y = this.height(x, z); if (y < 2.2) continue; if (this.towns.some(t => Math.hypot(t.x - x, t.z - z) < t.r + 82)) continue; spots[y > 48 + rnd(c, k) * 40 ? 1 : (rnd(c, k + 40) < .2 ? 1 : 0)].push(x, y - .2, z, .75 + rnd(c, k + 60) * .8); } }
    // lots nobody has built on are small greens with trees
    this.towns.forEach((t, ti) => { const taken = new Set(this.buildings.filter(b => b.town === ti).map(b => Math.round(b.x) + ',' + Math.round(b.z))), nz = (t.r / 56 | 0) + 2, nx = (t.r / 122 | 0) + 2; for (let b = -nz; b <= nz; b++) for (let a = -nx; a < nx; a++) for (let l = 0; l < 5; l++) for (const sd of [17, -17]) { const x = t.x + a * 122 + 17 + l * 22, z = t.z + b * 56 + sd, d = Math.hypot(x - t.x, z - t.z), q = rnd(x * .37, z * .53); if (d > t.r + 50 || d < 52 || taken.has(Math.round(x) + ',' + Math.round(z)) || Math.abs(z - t.z) < 26 && Math.abs(x - t.x) < 60) continue; const n = q < .25 ? 1 : q < .7 ? 3 : 5; for (let k = 0; k < n; k++) { const px = x + (rnd(q, k) - .5) * 17, pz = z + (rnd(q, k + 7) - .5) * 14, y = this.height(px, pz); if (y > 1.5) spots[rnd(q, k + 3) < .15 ? 1 : 0].push(px, y - .1, pz, .6 + rnd(q, k + 5) * .55); } } });
    const o = new THREE.Object3D(), col = new THREE.Color(); spots.forEach((s, k) => { const n = s.length / 4, m = this.inst('tree' + k, geo[k], this.matB, n); m.castShadow = true; for (let i = 0; i < n; i++) { o.position.set(s[i * 4], s[i * 4 + 1], s[i * 4 + 2]); o.rotation.set(0, i * 2.4, 0); const q = s[i * 4 + 3] * (k ? 1.25 : 1); o.scale.set(q, q * (.9 + rnd(i) * .3), q); o.updateMatrix(); m.setMatrixAt(i, o.matrix); const v = .75 + rnd(i, 4) * .4; col.setRGB(v * (.92 + rnd(i, 5) * .25), v, v * .9); m.setColorAt(i, col); } m.instanceMatrix.needsUpdate = true; m.instanceColor.needsUpdate = true; });
  }

  // ---------- people
  placePeople() {
    const n = this.pn, pb = this.pb, by = this.byId = new Map(this.buildings.map(b => [b.id, b])), cap = this.pcap || 0;
    if (n > cap) this.makeCrowd(Math.ceil(n * 1.25) + 50); const A = this.iA.array, Bq = this.iB.array, D = this.iT.array, Cc = this.iC.array; const c = new THREE.Color();
    for (let i = 0; i < n; i++) { const q = i * PS, id = pb[q], age = pb[q + 1], st = pb[q + 3], town = this.towns[pb[q + 6]], home = by.get(pb[q + 4]), work = by.get(pb[q + 5]), r1 = rnd(id, 1), r2 = rnd(id, 2), r3 = rnd(id, 3), parks = this.pub[pb[q + 6]], spare = parks[(r3 * parks.length) | 0] || this.plaza[pb[q + 6]];
      let h = home || spare, d = work, dep, ret, mode = 0, rad = 0;
      if (st === 6 && this.prison) { d = this.prison; dep = -500; ret = 500; mode = 1; rad = 9; } else if (pb[q + 14] > 0) { d = this.plaza[pb[q + 6]]; dep = 7 + r1 * 3; ret = 21 + r2 * 2; mode = 1; rad = 17; }
      else if (d && age >= 5) { const sc = d.type === T.SCHOOL && st === 1; dep = sc ? 7 + r1 * 1.2 : 5.8 + r1 * 4; ret = sc ? 14 + r2 * 2.5 : 15 + r2 * 4.2; if (d.type === T.FARM || d.type === T.MINE || d.type === T.YARD) { mode = 1; rad = d.type === T.FARM ? 48 : 9; } }
      else if (age >= 4 && r1 < .72) { d = spare; dep = 7.5 + r2 * 9; ret = dep + 2.5 + r3 * 3; if (d.type !== T.SHOP) { mode = 1; rad = d.type === T.PLAZA ? 20 : 8; } } else { d = spare; dep = 900; ret = 901; }
      if (!home) { mode = 2; h = this.pub[pb[q + 6]].find(b => b.type === T.PARK) || spare; } if (!h || !d || !town) { D[i * 4 + 3] = 0; continue; }
      const zh = town.z + Math.round((h.z - town.z) / 56) * 56, zw = town.z + Math.round((d.z - town.z) / 56) * 56, xs = town.x + Math.round((d.x - town.x) / 122) * 122;
      A.set([h.x + (r2 - .5) * 3, h.z, zh, xs], i * 4); Bq.set([zw, d.x + (r3 - .5) * 4, d.z, mode + Math.min(.9, rad / 100)], i * 4); const size = age < 17 ? .42 + age / 17 * .55 : 1; D.set([dep, ret, r1, size * (pb[q + 2] ? .94 : 1.02) * (.95 + r2 * .1)], i * 4);
      c.setHSL([.02, .58, .1, .55, .33, .95, .62, .08][(rnd(id, 6) * 8) | 0], .18 + .4 * r3, .3 + .4 * rnd(id, 7)); if (st === 0 || st === 1) c.offsetHSL(0, .2, .08); Cc.set([c.r, c.g, c.b, pb[q + 14] > 0 ? 1 : 0], i * 4); }
    this.crowd.geometry.instanceCount = n; for (const a of [this.iA, this.iB, this.iT, this.iC]) a.needsUpdate = true;
  }
  makeCrowd(cap) {
    this.pcap = cap; if (this.crowd) { this.scene.remove(this.crowd); this.crowd.geometry.dispose(); } const g = Shapes.person(), at = (k, n) => { const a = new THREE.InstancedBufferAttribute(new Float32Array(cap * n), n); g.setAttribute(k, a); return a; }; this.iA = at('iA', 4); this.iB = at('iB', 4); this.iT = at('iT', 4); this.iC = at('iC', 4); this.iO = at('iO', 4);
    const head = `attribute vec4 iA,iB,iT,iC,iO;attribute float part,tone;uniform float time,hour,big;varying vec4 vO;varying float vT;varying vec3 vC;${HFUN}
     mat3 rotY(float a){float c=cos(a),s=sin(a);return mat3(c,0.,-s,0.,1.,0.,s,0.,c);} mat3 rotX(float a){float c=cos(a),s=sin(a);return mat3(1.,0.,0.,0.,c,s,0.,-s,c);}
     vec3 gP;float gA,gW,gS;mat3 limb;
     void locate(){vec2 h=iA.xy,w=iB.yz;float zh=iA.z,xs=iA.w,zw=iB.x;float l1=abs(zh-h.y),l2=abs(xs-h.x),l3=abs(zw-zh),l4=abs(w.x-xs),l5=abs(w.y-zw);float L=l1+l2+l3+l4+l5;float k=${(HOUR * WALK).toFixed(2)};
      float s=hour<iT.x?0.:(hour<iT.y?min(L,(hour-iT.x)*k):L-min(L,(hour-iT.y)*k));bool back=hour>=iT.y;float md=floor(iB.w);float rad=fract(iB.w)*100.;vec2 p,d;float side=3.3+iT.z*1.2;bool go=s>0.&&s<L;
      if(s<l1){p=vec2(h.x,mix(h.y,zh,s/max(l1,.01)));d=vec2(0.,sign(zh-h.y));}else if(s<l1+l2){float q=(s-l1)/max(l2,.01);p=vec2(mix(h.x,xs,q),zh);d=vec2(sign(xs-h.x),0.);}else if(s<l1+l2+l3){float q=(s-l1-l2)/max(l3,.01);p=vec2(xs,mix(zh,zw,q));d=vec2(0.,sign(zw-zh));side+=1.2;}else if(s<L-l5){float q=(s-l1-l2-l3)/max(l4,.01);p=vec2(mix(xs,w.x,q),zw);d=vec2(sign(w.x-xs),0.);}else{p=vec2(w.x,mix(zw,w.y,(s-L+l5)/max(l5,.01)));d=vec2(0.,sign(w.y-zw));}
      if(back)d=-d;float e=min(1.,min(s,L-s)/12.);if(go)p+=vec2(-d.y,d.x)*side*e;gW=go?1.:0.;gS=go?1.:0.;float ph=iT.z*6.283+iC.x*9.;
      if(!go&&s>=L&&md>.5){float t=time*.05+ph;vec2 a=vec2(sin(t*1.3+ph*3.)+sin(t*.7+ph*7.),cos(t*1.1+ph*5.)+sin(t*.6+ph*2.))*.5;p=w+(vec2(cos(ph*11.),sin(ph*13.))*.75+a*.35)*rad;d=vec2(cos(t*2.+ph),sin(t*2.+ph*2.));gS=1.;gW=.35;if(iC.w>.5){d=-normalize(p-w+.01);gW=0.;}}
      if(!go&&s<=0.&&md>1.5){p=h+vec2(cos(ph),sin(ph))*6.;gS=1.;gW=0.;d=vec2(cos(ph*3.),sin(ph*3.));}
      if(iT.w<=0.)gS=0.;gA=atan(d.x,d.y);gP=vec3(p.x,max(hAt(p),1.2)+.16,p.y);
      float sw=sin((s+time*gW*2.)*1.55+ph)*.62*gW;float a=0.;vec3 pv=vec3(0.);if(part==1.){a=sw;pv.y=.86;}else if(part==2.){a=-sw;pv.y=.86;}else if(part==3.){a=-sw*.8;pv.y=1.4;}else if(part==4.){a=sw*.8;pv.y=1.4;if(iC.w>.5)a=-2.4+.2*sin(time*3.+ph);}else if(part==5.){if(iC.w<.5)gS*=0.;}
      limb=rotX(a);gLp=pv;}`.replace('mat3 limb;', 'mat3 limb;vec3 gLp;');
    const vert = 'locate();vec3 lp=limb*(position-gLp)+gLp;float sz=iT.w*big*gS;vec3 transformed=rotY(gA)*(lp*vec3(1.,1.,1.))*sz+gP;if(gS<.5)transformed=vec3(0.,-900.,0.);';
    const patch = s => { Object.assign(s.uniforms, { time: uni.time, hour: uni.hour, big: uni.big, hmap: uni.hmap, over: uni.over, night: uni.night }); s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\n' + head).replace('#include <begin_vertex>', vert + 'vO=iO;vT=tone;vC=iC.rgb;'); };
    const m = new THREE.MeshLambertMaterial(); m.onBeforeCompile = s => { patch(s); s.vertexShader = s.vertexShader.replace('#include <beginnormal_vertex>', 'locate();vec3 objectNormal=rotY(gA)*limb*normal;').replace('locate();vec3 lp', 'vec3 lp').replace('varying float vT;', 'varying float vT;varying float vR;').replace('vC=iC.rgb;', 'vC=iC.rgb;vR=iT.z;');
      s.fragmentShader = s.fragmentShader.replace('#include <common>', '#include <common>\nuniform float over,night;varying vec4 vO;varying float vT,vR;varying vec3 vC;').replace('#include <color_fragment>', `vec3 sk=vR<.45?vec3(.80,.56,.42):vR<.7?vec3(.62,.40,.27):vR<.87?vec3(.38,.23,.15):vec3(.20,.12,.08);vec3 hr=fract(vR*7.)<.35?vec3(.05,.035,.03):fract(vR*7.)<.7?vec3(.16,.085,.04):fract(vR*7.)<.88?vec3(.42,.28,.11):vec3(.45,.43,.41);
       vec3 c=vT<.5?sk:vT<1.5?vC:vT<2.5?mix(vec3(.05,.07,.12),vec3(.22,.19,.15),step(.5,fract(vR*13.))):vT<3.5?hr:vT<4.5?vec3(.05):vec3(.95,.93,.88);if(over>.01&&vT<2.5&&vT>.5)c=mix(c,vO.rgb,over*vO.a);diffuseColor.rgb=c;`).replace('#include <emissivemap_fragment>', '#include <emissivemap_fragment>\ntotalEmissiveRadiance+=diffuseColor.rgb*night*.10;'); };
    this.crowd = new THREE.Mesh(g, m); this.crowd.frustumCulled = false; this.crowd.castShadow = true; this.crowd.receiveShadow = true; const dm = new THREE.MeshDepthMaterial({ depthPacking: THREE.RGBADepthPacking }); dm.onBeforeCompile = patch; this.crowd.customDepthMaterial = dm; this.scene.add(this.crowd);
  }
  whereIs(i) { // the same walk as in the shader, for clicking and following
    const A = this.iA.array, B = this.iB.array, D = this.iT.array, C = this.iC.array, a = i * 4, hx = A[a], hz = A[a + 1], zh = A[a + 2], xs = A[a + 3], zw = B[a], wx = B[a + 1], wz = B[a + 2], md = Math.floor(B[a + 3]), rad = (B[a + 3] % 1) * 100, h = this.hour, l = [Math.abs(zh - hz), Math.abs(xs - hx), Math.abs(zw - zh), Math.abs(wx - xs), Math.abs(wz - zw)], L = l.reduce((x, y) => x + y), k = HOUR * WALK;
    let s = h < D[a] ? 0 : h < D[a + 1] ? Math.min(L, (h - D[a]) * k) : L - Math.min(L, (h - D[a + 1]) * k); const ph = D[a + 2] * 6.283 + C[a] * 9, t = uni.time.value * .05 + ph; if (D[a + 3] <= 0) return null;
    if (s >= L) { if (md < 1) return { x: wx, z: wz, in: true }; const ax = (Math.sin(t * 1.3 + ph * 3) + Math.sin(t * .7 + ph * 7)) * .5, az = (Math.cos(t * 1.1 + ph * 5) + Math.sin(t * .6 + ph * 2)) * .5; return { x: wx + (Math.cos(ph * 11) * .75 + ax * .35) * rad, z: wz + (Math.sin(ph * 13) * .75 + az * .35) * rad }; } if (s <= 0) return md > 1 ? { x: hx + Math.cos(ph) * 6, z: hz + Math.sin(ph) * 6 } : { x: hx, z: hz, in: true };
    const P = [[hx, hz], [hx, zh], [xs, zh], [xs, zw], [wx, zw], [wx, wz]]; let side = 3.3 + D[a + 2] * 1.2, S = s; const e = Math.min(1, Math.min(S, L - S) / 12) * (h >= D[a + 1] ? -1 : 1); for (let j = 0; j < 5; j++) { if (s <= l[j] || j === 4) { const q = l[j] ? s / l[j] : 0, dx = Math.sign(P[j + 1][0] - P[j][0]), dz = Math.sign(P[j + 1][1] - P[j][1]); if (j === 2) side += 1.2; return { x: lerp(P[j][0], P[j + 1][0], q) - dz * side * e, z: lerp(P[j][1], P[j + 1][1], q) + dx * side * e }; } s -= l[j]; }
  }
  indexOf(id) { for (let i = 0; i < this.pn; i++) if (this.pb[i * PS] === id) return i; return -1; }

  // ---------- colouring by data. f(person row offset, buffer) -> [r,g,b] or null
  setOverlay(o) {
    this.overlay = o; this.overGoal = o ? 1 : 0; if (!o) return; const pb = this.pb, O = this.iO.array, sum = new Map(); for (let i = 0; i < this.pn; i++) { const c = o.color(pb, i * PS); if (!c) { O[i * 4 + 3] = 0; continue; } O.set([c.r, c.g, c.b, 1], i * 4); const h = pb[i * PS + 4]; if (h >= 0) { const s = sum.get(h) || [0, 0, 0, 0]; s[0] += c.r; s[1] += c.g; s[2] += c.b; s[3]++; sum.set(h, s); } } this.iO.needsUpdate = true;
    for (const [k, m] of Object.entries(this.meshes)) { if (k.startsWith('tree') || k === 'car' || k === 'boat' || k === 'rotor') continue; const a = m.geometry.attributes.aOver; m.userData.ids.forEach((id, i) => { const s = sum.get(id); if (s) a.array.set([s[0] / s[3], s[1] / s[3], s[2] / s[3], 1], i * 4); else a.array.set([.52, .53, .52, .8], i * 4); }); a.needsUpdate = true; }
  }

  // ---------- traffic
  makeCars() {
    const n = clamp(Math.round(this.pn / 38), 30, 170); this.cars = []; for (let i = 0; i < n; i++) this.cars.push({ s: 0, L: 0, v: 13 + rnd(i) * 7, i }); const m = this.inst('car', Shapes.car(), this.matB, n), c = new THREE.Color(), pal = ['#e9e9e6', '#2b3338', '#a3342b', '#3a5d86', '#8c9296', '#d4b04a', '#4c6b52', '#f4f4f2']; for (let i = 0; i < n; i++) m.setColorAt(i, c.set(pal[(rnd(i, 3) * 8) | 0])); m.instanceColor.needsUpdate = true;
    const port = this.buildings.find(b => b.type === T.PORT); this.boats = port ? [0, 1, 2].map(i => ({ port, a: i * 2.1, i })) : []; if (port) this.inst('boat', Shapes.boat(), this.matB, 3);
  }
  route(c) {
    const long = this.roads.length && rnd(c.i, uni.time.value) < .4; let P; if (long) { const r = this.roads[(Math.random() * this.roads.length) | 0]; P = Math.random() < .5 ? r.slice() : r.slice().reverse(); } else { const t = this.towns[Math.random() < .5 ? 0 : (Math.random() * this.towns.length) | 0], snap = () => [t.x + Math.round((Math.random() * 2 - 1) * t.r * .75 / 122) * 122, t.z + Math.round((Math.random() * 2 - 1) * t.r * .75 / 56) * 56], a = snap(), b = snap(); P = [[a[0] - 60, a[1]], [b[0], a[1]], [b[0], b[1]], [b[0] + 55, b[1]]]; }
    c.P = P; c.l = []; c.L = 0; for (let i = 0; i + 1 < P.length; i++) { const d = Math.hypot(P[i + 1][0] - P[i][0], P[i + 1][1] - P[i][1]); c.l.push(d); c.L += d; } c.s = c.fresh ? 0 : Math.random() * c.L; c.fresh = true;
  }
  moveCars(dt) {
    const m = this.meshes.car; if (!m || !this.cars) return; const o = this.dummy ||= new THREE.Object3D(), few = lerp(1, .35, uni.night.value), sc = Math.min(uni.big.value, 2.2); this.cars.forEach((c, i) => { if (!c.P || c.s >= c.L) this.route(c); c.s += c.v * dt; let s = c.s, k = 0; while (k < c.l.length - 1 && s > c.l[k]) s -= c.l[k++]; const a = c.P[k], b = c.P[k + 1], q = c.l[k] ? Math.min(1, s / c.l[k]) : 0, dx = (b[0] - a[0]) / (c.l[k] || 1), dz = (b[1] - a[1]) / (c.l[k] || 1), x = lerp(a[0], b[0], q) - dz * 2, z = lerp(a[1], b[1], q) + dx * 2, y = Math.max(1.6, this.height(x, z)); o.position.set(x, y + .2, z); const ta = Math.atan2(dx, dz); let d = ta - (c.a ?? ta); d = Math.atan2(Math.sin(d), Math.cos(d)); c.a = (c.a ?? ta) + d * Math.min(1, dt * 6); const sl = Math.atan2(this.height(x + dx * 4, z + dz * 4) - this.height(x - dx * 4, z - dz * 4), 8); o.rotation.set(-sl, c.a, 0, 'YXZ'); o.scale.setScalar(i / this.cars.length < few ? sc : 0); o.updateMatrix(); m.setMatrixAt(i, o.matrix); }); m.instanceMatrix.needsUpdate = true;
    const w = this.meshes.boat; if (w && this.boats.length) { this.boats.forEach((b, i) => { const p = b.port, out = Math.atan2(p.x - this.towns[p.town].x, p.z - this.towns[p.town].z), t = uni.time.value * .014 + b.a, R = 330 + i * 120, x = p.x + Math.sin(out) * (R + 60) + Math.sin(t) * R, z = p.z + Math.cos(out) * (R + 60) + Math.cos(t) * R; o.position.set(x, .3 + Math.sin(uni.time.value * .8 + i) * .25, z); o.rotation.set(0, t + Math.PI / 2, Math.sin(uni.time.value * .6 + i) * .02, 'YXZ'); o.scale.setScalar(this.height(x, z) < -2 || Math.max(Math.abs(x), Math.abs(z)) > HALF ? 1.5 : 0); o.updateMatrix(); w.setMatrixAt(i, o.matrix); }); w.instanceMatrix.needsUpdate = true; }
    const r = this.meshes.rotor; if (r && this.mills) { this.mills.forEach((b, i) => { o.position.set(b.x, this.yOf(b) + 44.6, b.z + 0); o.rotation.set(0, b.rot, 0); o.scale.setScalar(1); o.updateMatrix(); o.matrix.multiply(new THREE.Matrix4().makeTranslation(0, 0, 3.4)).multiply(new THREE.Matrix4().makeRotationZ(uni.time.value * 1.1 + i)); r.setMatrixAt(i, o.matrix); }); r.instanceMatrix.needsUpdate = true; }
  }

  // ---------- camera
  controls() {
    const c = this.canvas, g = this.goal, P = new Map(); this.keys = new Set(); c.addEventListener('contextmenu', e => e.preventDefault());
    const ground = (x, y) => { const r = c.getBoundingClientRect(), v = new THREE.Vector3((x - r.left) / r.width * 2 - 1, -(y - r.top) / r.height * 2 + 1, .5).unproject(this.cam).sub(this.cam.position).normalize(), h = this.t.y; if (v.y > -.02) return null; const k = (h - this.cam.position.y) / v.y; return [this.cam.position.x + v.x * k, this.cam.position.z + v.z * k]; };
    const pan = (dx, dy) => { const k = g.d / this.h * 1.0, s = Math.sin(g.yaw), q = Math.cos(g.yaw); g.x -= (dx * q + dy * s / Math.sin(Math.max(.35, g.pitch))) * k; g.z -= (-dx * s + dy * q / Math.sin(Math.max(.35, g.pitch))) * k; this.follow = -1; };
    const zoom = (f, x, y) => { const d = clamp(g.d * f, 16, 6200), a = ground(x, y), k = 1 - d / g.d; if (a && this.follow < 0) { g.x += (a[0] - g.x) * k; g.z += (a[1] - g.z) * k; } g.d = d; };
    c.addEventListener('pointerdown', e => { c.setPointerCapture(e.pointerId); P.set(e.pointerId, [e.clientX, e.clientY]); this.moved = P.size > 1 ? 99 : 0; this.down = [e.clientX, e.clientY]; });
    c.addEventListener('pointermove', e => { const p = P.get(e.pointerId); if (!p) return; const dx = e.clientX - p[0], dy = e.clientY - p[1]; this.moved += Math.abs(dx) + Math.abs(dy); if (P.size === 2) { const o = [...P.entries()].find(q => q[0] !== e.pointerId)[1], a = Math.hypot(p[0] - o[0], p[1] - o[1]), b = Math.hypot(e.clientX - o[0], e.clientY - o[1]), t0 = Math.atan2(p[1] - o[1], p[0] - o[0]), t1 = Math.atan2(e.clientY - o[1], e.clientX - o[0]); zoom(clamp(a / Math.max(b, 1), .8, 1.25), (e.clientX + o[0]) / 2, (e.clientY + o[1]) / 2); g.yaw += Math.atan2(Math.sin(t1 - t0), Math.cos(t1 - t0)); g.pitch = clamp(g.pitch + dy * .002, .12, 1.5); } else if (e.buttons & 6 || e.ctrlKey || e.shiftKey) { g.yaw -= dx * .006; g.pitch = clamp(g.pitch + dy * .005, .1, 1.52); } else pan(dx, dy); P.set(e.pointerId, [e.clientX, e.clientY]); });
    const up = e => { if (P.delete(e.pointerId) && this.moved < 6 && e.type === 'pointerup' && e.button === 0) this.pick(e.clientX, e.clientY); }; c.addEventListener('pointerup', up); c.addEventListener('pointercancel', up);
    c.addEventListener('wheel', e => { e.preventDefault(); zoom(Math.exp(clamp(e.deltaY, -120, 120) * .0016), e.clientX, e.clientY); }, { passive: false });
    addEventListener('keydown', e => { if (!/INPUT|SELECT|TEXTAREA/.test(e.target.tagName) && !e.ctrlKey && !e.metaKey) this.keys.add(e.key.toLowerCase()); }); addEventListener('keyup', e => this.keys.delete(e.key.toLowerCase())); addEventListener('blur', () => this.keys.clear()); this.pan = pan;
  }
  fly(x, z, d) { Object.assign(this.goal, { x, z }); if (d) this.goal.d = d; this.follow = -1; }
  makeRing() { this.ring = new THREE.Mesh(new THREE.RingGeometry(.8, 1.05, 40).rotateX(-Math.PI / 2), new THREE.MeshBasicMaterial({ color: '#e8432e', depthTest: false, transparent: true, opacity: .95, toneMapped: false })); this.ring.renderOrder = 20; this.ring.visible = false; this.scene.add(this.ring); this.follow = -1; this.selP = -1; this.selB = -1; }
  select(kind, id) { this.selP = kind === 'person' ? id : -1; this.selB = kind === 'building' ? id : -1; this.follow = -1; }
  goTo(id) { const i = this.indexOf(id), w = i >= 0 && this.whereIs(i); this.select('person', id); if (w) { this.fly(w.x, w.z, Math.min(this.goal.d, 70)); this.follow = id; } }
  pick(cx, cy) {
    const r = this.canvas.getBoundingClientRect(), x = cx - r.left, y = cy - r.top, v = new THREE.Vector3(); let best = -1, bd = 15; if (this.now.d < 700) for (let i = 0; i < this.pn; i++) { const w = this.whereIs(i); if (!w || w.in) continue; v.set(w.x, Math.max(1.2, this.height(w.x, w.z)) + uni.big.value, w.z).project(this.cam); if (v.z > 1) continue; const d = Math.hypot((v.x + 1) / 2 * r.width - x, (1 - v.y) / 2 * r.height - y); if (d < bd) { bd = d; best = i; } }
    if (best >= 0) return this.onpick?.('person', this.pb[best * PS]);
    const ray = this.ray ||= new THREE.Raycaster(); ray.setFromCamera(new THREE.Vector2(x / r.width * 2 - 1, 1 - y / r.height * 2), this.cam); let hit = null; for (const [k, m] of Object.entries(this.meshes)) { if (k.startsWith('tree') || ['car', 'boat', 'rotor'].includes(k) || !m.count) continue; const h = ray.intersectObject(m)[0]; if (h && (!hit || h.distance < hit.distance)) { hit = h; hit.id = m.userData.ids[h.instanceId]; } }
    hit ? this.onpick?.('building', hit.id) : this.onpick?.(null);
  }

  // ---------- each frame
  frame(t = performance.now(), force) {
    const dt = force ? (t - this.last) / 1000 : Math.min(.1, (t - this.last) / 1000); this.last = t; uni.time.value += dt; if (!this.freezeSun) this.hour = (this.hour + dt / HOUR) % 24; uni.hour.value = this.hour;
    const g = this.goal, n = this.now, K = this.keys, v = 420 * dt; if (K.size) { if (K.has('w') || K.has('arrowup')) this.pan(0, v); if (K.has('s') || K.has('arrowdown')) this.pan(0, -v); if (K.has('a') || K.has('arrowleft')) this.pan(v, 0); if (K.has('d') || K.has('arrowright')) this.pan(-v, 0); if (K.has('q')) g.yaw -= dt * 1.4; if (K.has('e')) g.yaw += dt * 1.4; if (K.has('+') || K.has('=')) g.d = Math.max(16, g.d * (1 - dt)); if (K.has('-')) g.d = Math.min(6200, g.d * (1 + dt)); }
    if (this.follow >= 0) { const i = this.indexOf(this.follow), w = i >= 0 && this.whereIs(i); if (w) { g.x = w.x; g.z = w.z; } } g.x = clamp(g.x, -HALF, HALF); g.z = clamp(g.z, -HALF, HALF); const e = 1 - Math.exp(-dt * 7); for (const k in g) n[k] += (g[k] - n[k]) * e; if (!this.hgt) return;
    const gy = Math.max(0, this.height(n.x, n.z)) + 1.5; this.t.set(n.x, lerp(this.t.y, gy, e), n.z); const cp = Math.cos(n.pitch); this.cam.position.set(n.x + Math.sin(n.yaw) * cp * n.d, this.t.y + Math.sin(n.pitch) * n.d, n.z + Math.cos(n.yaw) * cp * n.d); this.cam.position.y = Math.max(this.cam.position.y, Math.max(0, this.height(this.cam.position.x, this.cam.position.z)) + 4); this.cam.lookAt(this.t); this.cam.near = clamp(n.d * .02, .5, 20); this.cam.updateProjectionMatrix(); uni.big.value = clamp(n.d / 130, 1, 4.2);
    // light
    const a = (this.hour - 6) / 12 * Math.PI, up = Math.sin(a), sd = uni.sun.value.set(-Math.cos(a) * .8, up, .45).normalize(), nt = uni.night.value = clamp((.10 - up) / .26, 0, 1), dusk = clamp(1 - up / .4, 0, 1) * (1 - nt); const ld = nt > .6 ? new THREE.Vector3(.4, .8, .3) : sd.clone().setY(Math.max(sd.y, .12)); const R = clamp(n.d * 1.05, 90, 2300); this.sun.target.position.copy(this.t); this.sun.position.copy(this.t).addScaledVector(ld.normalize(), 3200); const sc = this.sun.shadow.camera; if (Math.abs((sc.right || 0) - R) > R * .12) { sc.left = sc.bottom = -R; sc.right = sc.top = R; sc.near = 200; sc.far = 6400; sc.updateProjectionMatrix(); this.sun.shadow.normalBias = clamp(R * .0014, .1, 2.2); }
    this.sun.color.setRGB(lerp(1, .55, nt), lerp(lerp(.94, .66, dusk), .68, nt), lerp(lerp(.84, .4, dusk), 1, nt)); this.sun.intensity = lerp(3.3, .55, nt); this.hemi.intensity = lerp(1.75, .85, nt); this.hemi.color.setRGB(lerp(.78, .30, nt), lerp(.88, .40, nt), lerp(1, .72, nt)); const f = uni.sky.value.setRGB(lerp(lerp(.60, .80, dusk), .05, nt), lerp(lerp(.75, .60, dusk), .075, nt), lerp(lerp(.84, .52, dusk), .14, nt)); this.scene.fog.color.copy(f);const F=this.scene.fog;F.near=1500+n.d*1.25;F.far=7000+n.d*2.2;this.water.material.uniforms.fogN.value=F.near;this.water.material.uniforms.fogF.value=F.far; this.sky.position.copy(this.cam.position);
    uni.over.value += ((this.overGoal || 0) - uni.over.value) * e; if (this.smoke) this.smoke.material.uniforms.px.value = this.h * this.ratio * 1.25; for (const k of ['tree0', 'tree1']) if (this.meshes[k]) this.meshes[k].castShadow = n.d < 1100; if (this.crowd) { const q = this.crowd.geometry; this.crowd.castShadow = n.d < 420; q.setDrawRange(0, n.d < 380 ? q.userData.near : q.userData.far); } this.moveCars(dt); this.mark(); this.r.render(this.scene, this.cam); this.tagTowns(); this.pace(dt);
  }
  mark() { const o = this.ring; o.visible = false; if (this.selP >= 0) { const i = this.indexOf(this.selP), w = i >= 0 && this.whereIs(i); if (w) { o.visible = true; o.position.set(w.x, Math.max(1.2, this.height(w.x, w.z)) + .4, w.z); o.scale.setScalar(w.in ? 12 : 1.1 * uni.big.value); } } else if (this.selB >= 0) { const b = this.byId?.get(this.selB); if (b) { o.visible = true; o.position.set(b.x, this.yOf(b) + .5, b.z); o.scale.setScalar(b.type === T.HOUSE || b.type >= 5 && b.type <= 12 || b.type === 1 ? 14 : 28); } } }
  tagTowns() { const v = new THREE.Vector3(); this.towns.forEach((t, i) => { const e = this.tags?.[i]; if (!e) return; v.set(t.x, t.y + 60, t.z).project(this.cam); const on = v.z < 1 && Math.abs(v.x) < 1.1 && Math.abs(v.y) < 1.1 && this.now.d > 330; e.style.display = on ? '' : 'none'; if (on) e.style.transform = `translate(-50%,-50%) translate(${(v.x + 1) / 2 * this.w}px,${(1 - v.y) / 2 * this.h}px)`; }); }
  pace(dt) { if (dt > .045) this.slow++; else this.slow = Math.max(0, this.slow - 1); if (this.slow > 45 && !this.fixed) { this.slow = 0; if (this.ratio > .8) { this.ratio = Math.max(.8, this.ratio * .8); this.resize(); } else if (this.r.shadowMap.enabled) { this.sun.castShadow = false; this.r.shadowMap.enabled = false; } } }
}
