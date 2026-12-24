// Les trois couches, l’écran Phase, et la forme longue qui les fait entrer et sortir.
import { W, H, T, S, cl, tilt, doigts, alea, eucl, pas16, dire } from './etat.js';
import { son, vif, maint, tenu, sinus, bruit, impulsion, donnee } from './son.js';

const BL = '#FFF', NO = '#000';

/* Évènements visuels, montrés à l’instant où ils sonnent. */
let file = [];
export const vis = (t, f) => file.push([t, f]);
export function montreFile(t) {
  if (!file.length) return;
  const f = file.filter(q => q[0] <= t).sort((a, b) => a[0] - b[0]);
  if (f.length) { file = file.filter(q => q[0] > t); f.forEach(q => q[1]()); }
}
export const videFile = () => { file = []; trace.length = 0; };

/* Partition : chaque son laisse un trait. */
export const trace = [];
const trait = (t, y, h, l) => { trace.push([t, y, h, l]); if (trace.length > 1200) trace.splice(0, 300); };

/* ---------- Forme : 12 parties de 8 mesures, tirées du numéro ---------- */
export const FORME = {
  parties: [], n: 0, vu: -1,
  cree(r) {
    const creux = 4 + Math.floor(r() * 3);
    this.parties = Array.from({ length: 12 }, (_, i) => {
      const monte = i < 9 ? .3 + i * .085 : 1 - (i - 8) * .22;
      const e = i === creux ? .22 : cl(monte + (r() - .5) * .16, .15, 1);
      const solo = Math.floor(r() * 3), deux = (solo + 1 + Math.floor(r() * 2)) % 3;
      const c = [0, 0, 0]; c[solo] = 1; if (i !== creux) c[deux] = 1; if (i === 0) c[0] = 1; if (e > .66) c.fill(1);
      return { e, c, coupe: r() < .6 };
    });
    this.n = 0; this.vu = -1;
  },
  part() { return this.parties[Math.floor(this.n / 128) % 12]; },
  // présence d’une couche, pour le son (avance avec l’horloge)
  la(k) { return S.vue === 0 ? this.part().c[k] : S.vue === k + 1 ? 1 : 0; },
  // dernier temps avant un changement de partie : silence net
  coupe() { return this.n % 128 >= 124 && this.part().coupe && !S.fige; },
  dens() { return cl(S.dens * (.45 + this.part().e * .75), 0, 1); },
};
const joue = k => vif() && FORME.la(k) && !FORME.coupe();
const niv = () => S.vue === 0 ? .72 : 1;

/* ---------- 1. Code ---------- */
// voix : 0 sinus aigu, 1 clic, 2 bruit, 3 sinus médium, 4 impulsion
const HV = [.13, .17, .18, .2, .32], YV = HV.map((_, i) => HV.slice(0, i).reduce((a, b) => a + b, 0));
export const HC = .72;
export const COD = {
  cree(r) {
    this.r = r; this.regle = [30, 90, 110, 150][Math.floor(r() * 4)];
    this.f = 55 * (1 + Math.floor(r() * 3) * .25); this.aigu = [3520, 4400, 5280, 7040][Math.floor(r() * 4)];
    this.mat = { clicF: [200, 1800, 5200][Math.floor(r() * 3)], clicD: [.0008, .0014, .003][Math.floor(r() * 3)], bruF: [7000, 4200, 9500][Math.floor(r() * 3)], impD: [.09, .13, .2][Math.floor(r() * 3)], acc: [[4, 6, 8, 5], [4, 4, 7, 6], [3, 8, 5, 10]][Math.floor(r() * 3)] };
    this.m = [eucl(3 + Math.floor(r() * 4), 16, Math.floor(r() * 16)), eucl(7 + Math.floor(r() * 5), 16, Math.floor(r() * 4)), eucl(2 + Math.floor(r() * 3), 16, 4 + Math.floor(r() * 3)), eucl(5, 16, Math.floor(r() * 16)), eucl(3 + Math.floor(r() * 3), 16, 0)];
    this.vu = this.m.map(a => [...a]); this.hist = Array.from({ length: 14 }, () => Array(16).fill(0));
    this.i = -1; this.n = 0; this.fixe = -1;
  },
  seuil(v, i, d) { return ((v * 7 + i * 5 + (i * i) % 7) % 16) / 16 < d * .95 + .12 - tilt.y * .35; },
  mots() { return Array.from({ length: 16 }, (_, i) => this.m.reduce((s, l, v) => s | l[i] << v, 0)); },
  voix(v, t, i) {
    const f = this.f, q = this.mat, a = niv();
    if (v === 0) sinus(t, this.aigu * (1 + (i % 4) * .25), .022, .1 * a);
    else if (v === 1) bruit(t, q.clicD, .85 * a, q.clicF);
    else if (v === 2) bruit(t, i % 3 ? .012 : .045, .24 * a, q.bruF);
    else if (v === 3) sinus(t, f * q.acc[i % 4], .06, .26 * a);
    else impulsion(t, f * .9, .85 * a, q.impD);
    trait(t, YV[v], HV[v], [2, 1, i % 3 ? 4 : 9, 5, 11][v]);
  },
  pas(t) {
    const r = this.r, vrai = this.n % 16, a = joue(0);
    if (vrai === 0 && this.n && !S.fige) {
      const mots = this.engendre(), c = this.m.map(a => [...a]);
      vis(t, () => { this.hist.unshift(mots); this.hist.length = 14; this.vu = c; });
    }
    if (!S.begaie) this.fixe = -1; else if (this.fixe < 0) this.fixe = vrai;
    const i = S.begaie ? this.fixe : vrai, d = FORME.dens();
    const hasard = r(), h2 = r(), h3 = r();       // toujours tirés, pour que le numéro rejoue pareil
    const L = this.m.flatMap((l, v) => l[i] && this.seuil(v, i, d) ? [v] : []);
    if (a) {
      const k = S.begaie ? 3 : 1; for (let j = 0; j < k; j++) L.forEach(v => this.voix(v, t + j * pas16() / 3, i));
      if (!S.fige && hasard < S.bruit * .16) {    // accident : le pas bégaie, ou le code se lit à voix haute
        if (h3 < .4) { const w = this.m[Math.floor(h2 * 5)]; donnee(t, w, pas16() / 16, .12 * niv()); w.forEach((b, j) => trait(t + j * pas16() / 16, b ? .1 : .5, .14, .7)); }
        else { const n = 2 + Math.floor(h2 * 4); for (let j = 1; j < n; j++) this.voix(h3 < .7 ? 1 : 2, t + j * pas16() / n, i); }
      }
    }
    vis(t, () => { this.i = i; this.d = d; }); this.n++;
  },
  // le code d’une mesure engendre la suivante
  engendre() {
    const r = this.r, mots = this.mots(), v = Math.floor(r() * 5), l = this.m[v], R = this.regle, h = r(), k = 3 + Math.floor(r() * 4), o = Math.floor(r() * 16);
    if (h < .35 + S.bruit * .5) {
      const q = l.map((_, i) => R >> (l[(i + 15) % 16] << 2 | l[i] << 1 | l[(i + 1) % 16]) & 1), s = q.reduce((a, b) => a + b, 0);
      this.m[v] = s > 1 && s < [10, 14, 10, 10, 7][v] ? q : eucl(k, 16, o);
    } else this.m[v] = l.map((_, i) => l[(i + 1) % 16]);
    return mots;
  },
  pose(p) {
    const i = cl(Math.floor(p.x / W * 16), 0, 15), v = cl(YV.findLastIndex(y => p.y / (H * HC) >= y), 0, 4), k = i * 8 + v;
    if (k === p.k) return; p.k = k; if (p.val === undefined) p.val = this.m[v][i] ? 0 : 1;
    this.m[v][i] = this.vu[v][i] = p.val; if (p.val) this.voix(v, maint(), i);
  },
  touche(k) { const v = k % 5, i = Math.max(0, this.i); this.m[v][i] = this.vu[v][i] = 1; this.voix(v, maint(), i); },
  dessin(g) {
    const w = W / 16, h = H * HC, d = this.d ?? .5;
    if (this.i >= 0) { g.fillStyle = BL; g.fillRect(this.i * w, 0, w, h); }
    this.vu.forEach((l, v) => l.forEach((b, i) => {
      if (!b) return; g.fillStyle = i === this.i ? NO : BL; const x = i * w, y = YV[v] * h, k = HV[v] * h - 3;
      if (!this.seuil(v, i, d)) g.fillRect(x + w / 2 - .5, y + k / 2 - 3, 1, 6);
      else for (const [a, e] of TRAITS[v]) g.fillRect(x + a, y, e, k);
    }));
    let y = h + 8; g.fillStyle = BL;
    this.hist.forEach((m, j) => { const e = Math.max(3, 18 - j * 1.7); if (y < H) m.forEach((q, i) => { for (const [a, b] of barre(q)) g.fillRect(i * w + a, y, b, e); }); y += e + 2.5; });
  },
};
// chaque voix a sa façon de rayer sa case (25,6 px de large)
export const TRAITS = [[[11.8, 2]], [[6, 1.4], [17, 1.4]], [0, 1, 2, 3, 4, 5].map(j => [3 + j * 3.7, 1.5]), [[4, 6], [15, 6]], [[3, 19.6]]];
export const barre = q => [[1, 1.5], [5, 1.5], [8, 4], [14, 3], [16, 9]].filter((_, v) => q >> v & 1);

/* ---------- 2. Trame ---------- */
const RAP = [.25, .5, .75, 1, 1.5, 2, 3];     // battements par temps : calés sur le tempo
export const TRA = {
  cree(r) {
    this.r = r; this.genre = Math.floor(r() * 3); this.k = 2 + Math.floor(r() * 4); this.rap = RAP[1 + Math.floor(r() * 4)];
    this.ang = (r() < .5 ? -1 : 1) * (.05 + r() * .12); this.P = 11 + Math.floor(r() * 4); this.ph = 0; this.n = 0; this.vt = maint();
    this.cx = W * (.3 + r() * .4); this.cy = H * (.3 + r() * .4);
  },
  ecart() { return cl(this.rap * S.tempo / 60 + tilt.x * 4, .15, 9); },
  f() { return 55 * this.k; },
  avance(t0, t1) {
    for (;;) {                                 // de tour en tour : l’écart peut changer à chacun
      const e = this.ecart(), reste = (1 - this.ph) / e;
      if (t0 + reste > t1) { this.ph += (t1 - t0) * e; return; }
      t0 += reste; this.ph = 0; this.tour(t0);
    }
  },
  tour(t) {                                    // un tour de battement
    const r = this.r, n = this.n++, a = joue(1), v = niv(), e = this.ecart(), h = r(), q = r(), z = r(), y = r();
    if (a) {
      bruit(t, .0014, .7 * v, 200); trait(t, 0, 1, 1);
      if (n % 4 === 0) { impulsion(t, 50, .6 * v); trait(t, .62, .38, 9); }
      if (n % 3 === 1) { sinus(t + .25 / e, this.f() * 16, .018, .07 * v); trait(t + .25 / e, 0, .2, 2); }
      if (h < S.bruit * .7) { bruit(t, .02 + q * .06, .2 * v); trait(t, .3, .25, 7); }
      const u = Math.round(FORME.dens() * 5); for (let j = 1; j <= u; j++) if ((n * 5 + j * 3) % 7 < 4) { const s = t + j / (u + 1) / e; bruit(s, .0014, .26 * v, 200); trait(s, .4, .12, 1); }
    }
    vis(t, () => { this.vt = t; });
    if (!S.fige && !doigts.size && n % 8 === 7) {
      if (q < .4) this.rap = RAP[Math.floor(z * RAP.length)]; else if (q < .7) this.k = 2 + Math.floor(z * 7);
      else if (q < .85) { this.cx = W * (.2 + z * .6); this.cy = H * (.2 + y * .6); } else this.ang = (y < .5 ? -1 : 1) * (.03 + z * .2);
    }
  },
  texte() { return this.f() + ' Hz + ' + this.ecart().toFixed(1).replace('.', ',') + ' Hz'; },
  pose(p) { this.rap = RAP[cl(Math.floor(p.x / W * 7), 0, 6)]; this.k = 1 + Math.round((1 - p.y / H) * 11); dire(this.texte()); },
  touche(k) { this.k = k + 1; dire(this.texte()); },
  son() {
    this.o ??= [tenu(), tenu()]; const t = son.ac.currentTime, a = joue(1) ? .17 * niv() : 0;
    this.o.forEach((o, i) => { o.o.frequency.setTargetAtTime(this.f() + i * this.ecart(), t, .002); o.g.gain.setTargetAtTime(a, t, .004); });
  },
  grilles(now) {
    const e = Math.max(0, ((now - this.vt) * this.ecart()) % 1), an = this.ang + tilt.y * .25;
    return [{ P: this.P, d: 0, a: 0, cx: this.cx, cy: this.cy }, { P: this.P * (.984 - .006 * this.rap), d: e, a: an, cx: this.cx + an * 260, cy: this.cy + an * 160 }];
  },
  dessin(g, now) {
    g.fillStyle = g.strokeStyle = BL;
    this.grilles(now).forEach((q, i) => {
      g.save(); if (i) g.globalCompositeOperation = 'difference';
      if (this.genre === 2) { g.lineWidth = q.P / 2; g.beginPath(); for (let r = q.d * q.P; r < 700; r += q.P) { g.moveTo(q.cx + r, q.cy); g.arc(q.cx, q.cy, r, 0, T); } g.stroke(); }
      else { g.translate(W / 2, H / 2); g.rotate(q.a + (this.genre ? T / 4 : 0)); for (let x = -Math.ceil(340 / q.P) * q.P + q.d * q.P; x < 340; x += q.P) g.fillRect(x, -340, q.P / 2, 680); }
      g.restore();
    });
  },
};

/* ---------- 3. Signal ---------- */
const LON = [16, 12, 10, 7];
export const SIG = {
  cree(r) {
    this.r = r; const w = [.46, .27, .17, .1]; for (let i = 3; i > 0; i--) { const j = Math.floor(r() * (i + 1)); [w[i], w[j]] = [w[j], w[i]]; }   // tri par hasard = résultat différent selon le navigateur
    const h = [2, 5, 12, 40].map((a, i) => a + Math.floor(r() * [2, 3, 6, 16][i])); if (r() < .5) h.reverse(); let x = 0;
    this.b = w.map((q, i) => { const L = LON[i], b = { x: x * W, w: q * W, h: h[i], L, p: eucl(2 + Math.floor(r() * L * .5), L, Math.floor(r() * L)), fin: -1, ph: 0, tenu: false }; x += q; return b; });
    this.n = 0; this.fixe = -1;
  },
  haut: b => 1 - Math.log2(b.h) / 6.2 - .06,
  pas(t) {
    const r = this.r, a = joue(2), v = niv(), d = pas16(); if (!S.begaie) this.fixe = -1; else if (this.fixe < 0) this.fixe = this.n;
    const n = S.begaie ? this.fixe : this.n;
    this.b.forEach((b, i) => {
      if (this.n % b.L === 0 && this.n) { const q = [r(), r(), r(), r()]; if (!S.fige && q[0] < .3) { if (q[1] < .6) b.p = eucl(2 + Math.floor(q[2] * b.L * .55), b.L, Math.floor(q[3] * b.L)); else b.h = cl(Math.round(b.h * [.5, .75, 1.25, 1.5, 2][Math.floor(q[2] * 5)]), 2, 64); } }
      const s = n % b.L; if (!b.p[s] || ((s * 5 + i * 3) % 11) / 11 >= FORME.dens() + .25) return;
      const k = S.begaie ? 3 : 1, l = d * (1 + (s % 3 === 0)) * .62 * (1 + tilt.x * .5) / k, f = 55 * b.h;
      for (let j = 0; j < k; j++) { const u = t + j * d / 3; if (a && !b.tenu) { sinus(u, f, l, (f > 1500 ? .09 : f < 200 ? .4 : .22) * v); bruit(u, .0014, .32 * v, 200); trait(u, this.haut(b), .12, l * 60); } if (a || !vif()) vis(u, () => { b.fin = u + l; b.ph += .25; }); }
    });
    const h = r(), z = r(), y = r(); if (h < S.bruit * .22 && !S.fige) { if (a) { bruit(t, .03, .2 * v, 3000); trait(t, 0, 1, 3); } vis(t, () => { this.b[Math.floor(z * 4)].ph = y; }); }
    this.n++;
  },
  pose(p) { const i = this.b.findIndex(b => p.x < b.x + b.w), b = this.b[i < 0 ? 3 : i]; if (p.b && p.b !== b) p.b.tenu = false; p.b = b; b.tenu = true; b.h = cl(Math.round(2 * 32 ** (1 - p.y / H)), 2, 64); dire(55 * b.h + ' Hz'); },
  leve(p) { if (p.b) p.b.tenu = false; },
  touche(k) { const b = this.b[k % 4], t = maint(); b.fin = t + .25; b.ph += .25; sinus(t, 55 * b.h, .25, .25); trait(t, this.haut(b), .12, 14); },
  son() { this.o ??= this.b.map(tenu); const t = son.ac.currentTime; this.b.forEach((b, i) => { this.o[i].o.frequency.setTargetAtTime(55 * b.h, t, .002); this.o[i].g.gain.setTargetAtTime(b.tenu && vif() ? (b.h > 27 ? .08 : b.h < 4 ? .35 : .2) : 0, t, .002); }); },
  // période des rayures = 10 560 / fréquence : 110 Hz donne 96 px, 3 520 Hz donne 3 px
  rayures(b, now) { const P = 10560 / (55 * b.h), plein = b.tenu || now < b.fin, v = (b.ph + (b.tenu ? now * 1.2 : 0) + this.gl) % 1, L = []; for (let y = ((v + 1) % 1 - 1) * P; y < H; y += P) L.push([y, plein ? P / 2 : Math.min(1.4, P * .22)]); return L; },
  gl: 0, vu: null,                              // défilement ajouté par l’inclinaison, cumulé pour ne jamais sauter
  dessin(g, now) { this.gl += (now - (this.vu ?? now)) * tilt.y * 2; this.vu = now; g.fillStyle = BL; for (const b of this.b) for (const [y, e] of this.rayures(b, now)) g.fillRect(b.x + 1, y, b.w - 2, e); },
};
export const COUCHES = [COD, TRA, SIG];

/* ---------- 4. Phase : deux peignes identiques, l’un dérive, puis se recale. À part d’Ensemble ---------- */
const PEI = [[[0, .8]], [[0, .3], [.5, .3]], [0, 1, 2].map(j => [j * .3, .15]), [0, 1, 2, 3, 4].map(j => [j * .18, .08])];   // un son grave a des traits larges, un son aigu des traits fins
const net = x => Math.round(x * 2) / 2;            // bords nets : à l’unisson, le milieu est vraiment noir
const TRP = [.5, .75, 1, 1.5, 2, 3, 4];
export const PHA = {
  cree(r) {
    this.r = r; this.L = r() < .5 ? 16 : 12; this.f = 55 * [2, 2.5, 3][Math.floor(r() * 3)]; this.sens = r() < .5 ? -1 : 1; this.tenue = 1 + Math.floor(r() * 2); this.glisse = 1 + Math.floor(r() * 2);
    this.tr = 1; this.n = 0; this.ph = 0; this.tour = 0; this.reste = this.tenue * this.L; this.fixe = -1; this.nd = 0; this.main = null;
    this.vu = { t: maint(), d: 1, a: 0, b: 0 }; this.eclat = [[-1, 0], [-1, 0]]; this.fond = 0; this.motifs = 0; this.peigne(); this.pv = this.p;
  },
  peigne() {                                   // le motif : -1 rien, sinon la hauteur, de 0 grave à 3 aigu
    const r = this.r, L = this.L, bas = r() < .4; this.grave = this.motifs++ % 2 === 1 || bas && this.motifs > 1;   // un motif sur deux au moins descend d’une octave
    const g = this.grave, m = eucl(L / 2 + 1 + Math.floor(r() * 4), L, Math.floor(r() * L)); this.p = m.map((b, i) => { const h = r(); return !b ? -1 : i % 8 === 0 || g && h < .2 ? 0 : h < (g ? .68 : .35) ? 1 : h < (g ? .92 : .72) ? 2 : 3; });
    if (this.p.every(q => q)) this.p[0] = 0;   // toujours un grave, pour s’y retrouver
  },
  seuil(i, d) { return this.p[i] === 0 || ((i * 7 + 3) % 16) / 16 < d * .95 + .42 - tilt.y * .35; },
  voix(q, t, b) {
    const g = this.grave, f = this.f * this.tr * (g ? .5 : 1) * (b ? 1.5 : 1), v = b ? .8 : 1;       // le second peigne sonne une quinte plus haut
    if (q === 0) impulsion(t, 55, .6 * v, .1); else sinus(t, f * [0, 1, 4, 16][q], [0, .07, .045, .018][q] * (g ? 1.7 : 1), [0, g ? .32 : .26, .15, .08][q] * v);
    if (g && q === 1) sinus(t, f * 2, .12, .1 * v);
    bruit(t, .0014, .4 * v, b ? 5200 : 1800); trait(t, (b ? .52 : 0) + [.34, .24, .12, 0][q], .12, [9, 5, 3, 1.5][q]);
  },
  basse(t, a) {                                // au recalage : une basse longue, et le milieu s’inverse le temps qu’elle dure
    const l = pas16() * 3; if (a) { [.42, .17, .1].forEach((v, i) => sinus(t, this.f * .5 * (i + 1), l, v));   // les harmoniques 2 et 3 font deviner le grave aux petits haut-parleurs
      trait(t, .46, .06, l * 110); } if (a || !vif()) vis(t, () => { this.fond = t + l; });
  },
  frappe(k, t, b, a, d) {
    const i = ((k % this.L) + this.L) % this.L, q = this.p[i]; if (q < 0 || !this.seuil(i, d)) return;
    if (a) this.voix(q, t, b); if (a || !vif()) vis(t, () => { this.eclat[b] = [i, t + .07]; });
  },
  derive() {                                   // pas gagnés par pas, et si le peigne a le droit de s’arrêter
    if (S.fige || this.nd > 1) return [0, false];
    if (this.main !== null) return [this.main, false];
    if (Math.abs(tilt.x) > .02) return [tilt.x * .12, false];
    return this.reste > 0 ? [0, true] : [this.sens / (this.glisse * this.L), true];
  },
  pas(t) {
    const d = pas16(), a = joue(3), D = FORME.dens(), n = this.n; if (!S.begaie) this.fixe = -1; else if (this.fixe < 0) this.fixe = n;
    if (S.begaie) {
      const f = this.ph - Math.floor(this.ph); for (let j = 0; j < 3; j++) { this.frappe(this.fixe, t + j * d / 3, 0, a, D); this.frappe(this.fixe + Math.floor(this.ph), t + (j + f) * d / 3, 1, a, D); }
      const ph = this.ph; vis(t, () => { this.vu = { t, d, a: ph, b: ph }; }); this.n++; return;
    }
    const [v, seul] = this.derive(), ph = this.ph; let q = ph + v;
    if (v) { this.sens = v < 0 ? -1 : 1; this.reste = 0; }
    if (seul) {
      if (this.reste > 0) this.reste--;
      const but = v > 0 ? Math.floor(ph + 1e-9) + 1 : Math.ceil(ph - 1e-9) - 1;
      if (v && (v > 0 ? q >= but - 1e-6 : q <= but + 1e-6)) { q = but; this.reste = this.tenue * this.L; this.basse(t + d, a); }   // recalé
    }
    this.frappe(n, t, 0, a, D);
    const x = n + ph, y = n + 1 + q; for (let k = Math.ceil(x); k < y; k++) this.frappe(k, t + (k - x) / (y - x) * d, 1, a, D);
    this.ph = q; vis(t, () => { this.vu = { t, d, a: ph, b: q }; });
    if (q !== ph && q % this.L === 0) { this.ph = 0; if (!S.fige) { this.peigne(); const p = this.p; vis(t + d, () => { this.pv = p; this.vu = { t: t + d, d, a: 0, b: 0 }; }); } }   // tour complet, unisson : nouveau motif
    this.n++;
  },
  pose(p) {
    if (!p.pha) { p.pha = 1; this.nd++; } if (this.nd > 1) return dire('Phase tenue');
    const u = p.x / W * 2 - 1, s = Math.max(0, Math.abs(u) - .1) / .9; this.main = Math.sign(u) * s * s * .25; this.tr = TRP[cl(Math.floor((1 - p.y / H) * 7), 0, 6)];
    const c = (Math.abs(this.main) * 100).toFixed(1).replace('.', ','); dire(c === '0,0' ? 'sans dérive' : 'dérive ' + (u < 0 ? '-' : '+') + c + ' %');
  },
  leve(p) { if (p.pha) { p.pha = 0; this.nd--; if (!this.nd) this.main = null; } },
  touche(k) { const q = [1, 2, 3, 0][k % 4], t = maint(); this.tr = TRP[Math.min(6, k >> 1)]; this.voix(q, t, k & 1); },
  dessin(g, now) {
    const w = W / this.L, d = FORME.dens(), v = this.vu, ph = v.a + (v.b - v.a) * cl((now - v.t) / v.d, 0, 1), h = H * .64; g.save(); g.fillStyle = BL;
    [[0, 0], [H - h, ph]].forEach(([y, o], b) => {
      if (b) g.globalCompositeOperation = 'difference';                // là où ils se recouvrent, seul l’écart reste blanc
      this.pv.forEach((q, i) => {
        if (q < 0 || !this.seuil(i, d)) return; const x0 = (((i - o) % this.L) + this.L) % this.L * w, [e, fin] = this.eclat[b], T = e === i && now < fin ? [[0, .98]] : PEI[q];
        for (const x of [x0, x0 - W]) for (const [u, l] of T) { const A = net(x + u * w); g.fillRect(A, y, net(x + (u + l) * w) - A, h); }
      });
    });
    if (now < this.fond) g.fillRect(0, H - h, W, 2 * h - H);
    g.restore();
  },
};

/* ---------- 0. Ensemble : un écran, trois zones, découpe tirée du numéro ---------- */
export const ENS = {
  cree(r) {
    const a = .3 + r() * .2, b = .34 + r() * .3, k = Math.floor(r() * 4);
    const D = [
      [[0, 0, 1, a], [0, a, b, 1 - a], [b, a, 1 - b, 1 - a]], [[0, 1 - a, 1, a], [0, 0, b, 1 - a], [b, 0, 1 - b, 1 - a]],
      [[0, 0, 1, a], [0, a, 1, .62 - a * .5], [0, .62 + a * .5, 1, .38 - a * .5]], [[1 - b, 0, b, 1], [0, 0, 1 - b, 1 - a], [0, 1 - a, 1 - b, a]],
    ][k];
    this.z = D.map(([x, y, w, h]) => ({ x: x * W, y: y * H, w: w * W, h: h * H })); this.on = [1, 1, 1];
  },
  zone(p) { return Math.max(0, this.z.findIndex(z => p.x >= z.x && p.x < z.x + z.w && p.y >= z.y && p.y < z.y + z.h)); },
  local(p, i) { const z = this.z[i]; p.x = cl((p.x - z.x) / z.w, 0, 1) * W; p.y = cl((p.y - z.y) / z.h, 0, 1) * (i ? H : H * HC); },
  dessin(g, now) {
    this.z.forEach((z, i) => {
      if (!this.on[i]) return; g.save(); g.beginPath(); g.rect(z.x + 1.5, z.y + 1.5, z.w - 3, z.h - 3); g.clip();
      if (i === 1) { g.translate(z.x + z.w / 2 - W / 2, z.y + z.h / 2 - H / 2); } else { g.translate(z.x, z.y); g.scale(z.w / W, i ? 1 : z.h / (H * HC)); }
      COUCHES[i].dessin(g, now); g.restore();
    });
  },
};
