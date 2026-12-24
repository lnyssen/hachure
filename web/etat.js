// État partagé, hasard rejouable et petits outils.
export const W = 410, H = 502;            // l’écran de la carte, en pixels
export const T = Math.PI * 2;
export const cl = (v, a, b) => Math.max(a, Math.min(b, v));

export const S = {
  num: 0,          // le numéro du morceau : tout en découle
  vue: 0,          // 0 Ensemble, 1 Code, 2 Trame, 3 Signal, 4 Phase
  tempo: 120, dens: .6, bruit: .15, vol: .55,
  fige: false, begaie: false,
};
export const tilt = { x: 0, y: 0 };
export const doigts = new Map();

// Générateur pseudo-aléatoire (mulberry32) : même graine, même suite.
export const alea = s => () => {
  s = s + 0x6D2B79F5 | 0;
  let t = Math.imul(s ^ s >>> 15, 1 | s);
  t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t;
  return ((t ^ t >>> 14) >>> 0) / 4294967296;
};
export const melange = n => Math.floor(alea(n)() * 0x100000);
export const hex = n => n.toString(16).toUpperCase().padStart(5, '0');
export const eucl = (k, n, r = 0) => Array.from({ length: n }, (_, i) => ((i + r) * k) % n < k ? 1 : 0);
export const pas16 = () => 60 / S.tempo / 4;

// Message bref à l’écran.
export const mot = { t: '', fin: 0 };
export const dire = (t, d = 1.4) => { mot.t = t; mot.fin = performance.now() / 1000 + d; };
