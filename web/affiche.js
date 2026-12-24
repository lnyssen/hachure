// L’affiche : 64 mesures du même numéro, en vectoriel pur (rectangles et cercles), 500 × 700 mm.
import { W, H, S, alea, hex } from './etat.js';
import { COD, TRA, SIG, FORME, HC, TRAITS, barre } from './couches.js';
const n2 = v => +v.toFixed(2);
export function affiche() {
  const L = 1000, M = 56, l = L - 2 * M, R = [], rect = (x, y, w, h) => R.push(`M${n2(x)} ${n2(y)}h${n2(w)}v${n2(h)}h${n2(-w)}z`);
  // le Code, rejoué depuis le numéro sur 64 mesures, sans toucher au morceau en cours
  const c = Object.create(COD); c.cree(alea(S.num * 31 + 1)); const w = l / 16, k = w / 25.6; let y = M;
  const lignes = [];
  c.m.forEach((v, i) => { const h = [36, 46, 50, 56, 92][i]; v.forEach((b, j) => b && TRAITS[i].forEach(([a, e]) => rect(M + j * w + a * k, y, e * k, h))); y += h + 5; });
  y += 14; for (let j = 0; j < 64; j++) { for (let q = 0; q < 48; q++) c.r(); lignes.push(c.engendre()); }
  lignes.forEach((m, j) => { const h = 13 - 9.5 * j / 63; m.forEach((q, i) => barre(q).forEach(([a, e]) => rect(M + i * w + a * k, y, e * k, h))); y += h + 1.6; });
  y += 26; const h = 1400 - M - 46 - y;
  // le Signal, à droite
  const m = l * .5 + 6; SIG.b.forEach((b, i) => { const P = 10560 / (55 * b.h) * 1.1, x = M + m + b.x / W * (l - m), e = b.w / W * (l - m) - 3; for (let v = 0; v < h; v += P) rect(x, y + v, e, Math.min(P / 2, h - v)); });
  // la Trame, à gauche : deux grilles de traits fins superposées
  const G = TRA.grilles(TRA.vt), zw = m - 12, tr = G.map(q => { const o = [], P = q.P * .8; if (TRA.genre === 2) for (let r = P; r < 900; r += P) o.push(`<circle cx="${n2(M + zw * q.cx / W)}" cy="${n2(y + h * q.cy / H)}" r="${n2(r)}"/>`);
    else { const a = q.a + (TRA.genre ? Math.PI / 2 : 0), X = M + zw / 2, Y = y + h / 2, u = Math.cos(a), v = Math.sin(a); for (let x = -900; x < 900; x += P) o.push(`<path d="M${n2(X + u * x - v * 900)} ${n2(Y + v * x + u * 900)}L${n2(X + u * x + v * 900)} ${n2(Y + v * x - u * 900)}"/>`); }
    return `<g fill="none" stroke="#000" stroke-width="${n2(P * .5)}">${o.join('')}</g>`; }).join('');
  return `<svg xmlns="http://www.w3.org/2000/svg" width="500mm" height="700mm" viewBox="0 0 1000 1400"><rect width="1000" height="1400" fill="#fff"/><clipPath id="t"><rect x="${M}" y="${n2(y)}" width="${n2(zw)}" height="${n2(h)}"/></clipPath><g clip-path="url(#t)">${tr}</g><path d="${R.join('')}"/><g font-family="Inter Tight, Helvetica, Arial, sans-serif" font-size="22"><text x="${M}" y="1368">Hachure ${hex(S.num)}</text><text x="${L - M}" y="1368" text-anchor="end">64 mesures, règle ${COD.regle}</text></g></svg>`;
}
