#include "moteur.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static double cl(double v, double a, double b) { return v < a ? a : v > b ? b : v; }
static double arrondi(double v) { return floor(v + .5); }      // comme Math.round

double Alea::operator()() {
  s += 0x6D2B79F5u;
  uint32_t t = (s ^ s >> 15) * (1u | s);
  t = (t + (t ^ t >> 7) * (61u | t)) ^ t;
  return (t ^ t >> 14) / 4294967296.0;
}
uint32_t melange(uint32_t n) { Alea r{n}; return (uint32_t)(r() * 0x100000); }
static uint16_t eucl(int k, int n, int r) { uint16_t m = 0; for (int i = 0; i < n; i++) if (((i + r) * k) % n < k) m |= 1 << i; return m; }

/* ---------- forme ---------- */
void Forme::cree(Alea r) {
  int creux = 4 + r.de(3);
  for (int i = 0; i < 12; i++) {
    double monte = i < 9 ? .3 + i * .085 : 1 - (i - 8) * .22;
    double e = i == creux ? .22 : cl(monte + (r() - .5) * .16, .15, 1);
    int solo = r.de(3), deux = (solo + 1 + r.de(2)) % 3;
    Partie &q = p[i]; q.e = e; q.c[0] = q.c[1] = q.c[2] = false;
    q.c[solo] = true; if (i != creux) q.c[deux] = true; if (i == 0) q.c[0] = true; if (e > .66) q.c[0] = q.c[1] = q.c[2] = true;
    q.coupe = r() < .6;
  }
  n = 0;
}
double Moteur::dens() const { return cl(S.dens * (.45 + forme.part().e * .75), 0, 1); }

/* ---------- 1. Code ---------- */
void Code::cree(Alea a) {
  r = a; static const int RG[4] = {30, 90, 110, 150}, AI[4] = {3520, 4400, 5280, 7040}, AC[3][4] = {{4, 6, 8, 5}, {4, 4, 7, 6}, {3, 8, 5, 10}};
  static const double CF[3] = {200, 1800, 5200}, CD[3] = {.0008, .0014, .003}, BF[3] = {7000, 4200, 9500}, ID[3] = {.09, .13, .2};
  regle = RG[r.de(4)]; f = 55 * (1 + r.de(3) * .25); aigu = AI[r.de(4)];
  clicF = CF[r.de(3)]; clicD = CD[r.de(3)]; bruF = BF[r.de(3)]; impD = ID[r.de(3)]; memcpy(acc, AC[r.de(3)], sizeof acc);
  // les tirages sont rangés un à un : l’ordre d’évaluation des arguments n’est pas fixé en C++
  int k, o;
  k = 3 + r.de(4); o = r.de(16); m[0] = eucl(k, 16, o);
  k = 7 + r.de(5); o = r.de(4); m[1] = eucl(k, 16, o);
  k = 2 + r.de(3); o = 4 + r.de(3); m[2] = eucl(k, 16, o);
  o = r.de(16); m[3] = eucl(5, 16, o);
  k = 3 + r.de(3); m[4] = eucl(k, 16, 0);
  memset(hist, 0, sizeof hist); i = -1; n = 0; fixe = -1; d = .5;
}
bool Moteur::seuil(int v, int i, double d, double ty) { return ((v * 7 + i * 5 + (i * i) % 7) % 16) / 16.0 < d * .95 + .12 - ty * .35; }
void Code::engendre(uint8_t *mots, const Reglages &S) {
  for (int j = 0; j < 16; j++) { mots[j] = 0; for (int v = 0; v < 5; v++) mots[j] |= (m[v] >> j & 1) << v; }
  int v = r.de(5); double h = r(); int k = 3 + r.de(4), o = r.de(16); uint16_t l = m[v], q = 0; int s = 0;
  if (h < .35 + S.bruit * .5) {
    for (int j = 0; j < 16; j++) if (regle >> ((l >> (j + 15) % 16 & 1) << 2 | (l >> j & 1) << 1 | (l >> (j + 1) % 16 & 1)) & 1) { q |= 1 << j; s++; }
    static const int MAX[5] = {10, 14, 10, 10, 7}; m[v] = s > 1 && s < MAX[v] ? q : eucl(k, 16, o);
  } else m[v] = (uint16_t)(l >> 1 | l << 15);
}
void Moteur::voix(int v, double t, int i) {
  const Code &c = cod; double a = niv();
  if (v == 0) note(N_SINUS, t, c.aigu * (1 + (i % 4) * .25), .022, .1 * a);
  else if (v == 1) note(N_BRUIT, t, c.clicF, c.clicD, .85 * a);
  else if (v == 2) note(N_BRUIT, t, c.bruF, i % 3 ? .012 : .045, .24 * a);
  else if (v == 3) note(N_SINUS, t, c.f * c.acc[i % 4], .06, .26 * a);
  else note(N_IMPULSION, t, c.f * .9, c.impD, .85 * a);
}
void Moteur::pasCode(double t) {
  Code &c = cod; int vrai = c.n % 16; bool a = joue(0);
  if (vrai == 0 && c.n && !S.fige) { uint8_t mots[16]; c.engendre(mots, S); memmove(c.hist[1], c.hist[0], 13 * 16); memcpy(c.hist[0], mots, 16); }
  if (!S.begaie) c.fixe = -1; else if (c.fixe < 0) c.fixe = vrai;
  int i = S.begaie ? c.fixe : vrai; double d = dens(), hasard = c.r(), h2 = c.r(), h3 = c.r();
  if (a) {
    int k = S.begaie ? 3 : 1; for (int j = 0; j < k; j++) for (int v = 0; v < 5; v++) if (c.la(v, i) && seuil(v, i, d, S.ty)) voix(v, t + j * pas16() / 3, i);
    if (!S.fige && hasard < S.bruit * .16) {
      if (h3 < .4) note(N_DONNEE, t, 0, pas16() / 16, .12 * niv(), c.m[(int)(h2 * 5)]);
      else { int n = 2 + (int)(h2 * 4); for (int j = 1; j < n; j++) voix(h3 < .7 ? 1 : 2, t + j * pas16() / n, i); }
    }
  }
  c.i = i; c.d = d; c.n++;
}

/* ---------- 2. Trame ---------- */
static const double RAP[7] = {.25, .5, .75, 1, 1.5, 2, 3};
void Trame::cree(Alea a, double t) {
  r = a; genre = r.de(3); k = 2 + r.de(4); rap = RAP[1 + r.de(4)]; double s = r() < .5 ? -1 : 1; ang = s * (.05 + r() * .12); P = 11 + r.de(4);
  ph = 0; n = 0; vt = t; cx = LARGEUR * (.3 + r() * .4); cy = HAUTEUR * (.3 + r() * .4);
}
double Moteur::ecart() const { return cl(tra.rap * S.tempo / 60 + S.tx * 4, .15, 9); }
void Moteur::avanceTrame(double t0, double t1) {
  for (;;) { double e = ecart(), reste = (1 - tra.ph) / e; if (t0 + reste > t1) { tra.ph += (t1 - t0) * e; return; } t0 += reste; tra.ph = 0; tour(t0); }
}
void Moteur::tour(double t) {
  Trame &c = tra; int n = c.n++; bool a = joue(1); double v = niv(), e = ecart(), h = c.r(), q = c.r(), z = c.r(), y = c.r();
  if (a) {
    note(N_BRUIT, t, 200, .0014, .7 * v);
    if (n % 4 == 0) note(N_IMPULSION, t, 50, .13, .6 * v);
    if (n % 3 == 1) note(N_SINUS, t + .25 / e, fTrame() * 16, .018, .07 * v);
    if (h < S.bruit * .7) note(N_BRUIT, t, 7000, .02 + q * .06, .2 * v);
    int u = (int)arrondi(dens() * 5); for (int j = 1; j <= u; j++) if ((n * 5 + j * 3) % 7 < 4) note(N_BRUIT, t + j / (double)(u + 1) / e, 200, .0014, .26 * v);
  }
  c.vt = t;
  if (!S.fige && !doigts && n % 8 == 7) {
    if (q < .4) c.rap = RAP[(int)(z * 7)]; else if (q < .7) c.k = 2 + (int)(z * 7);
    else if (q < .85) { c.cx = LARGEUR * (.2 + z * .6); c.cy = HAUTEUR * (.2 + y * .6); } else c.ang = (y < .5 ? -1 : 1) * (.03 + z * .2);
  }
}

/* ---------- 3. Signal ---------- */
void Signal::cree(Alea a) {
  r = a; double w[4] = {.46, .27, .17, .1}; static const int LON[4] = {16, 12, 10, 7}, H0[4] = {2, 5, 12, 40}, H1[4] = {2, 3, 6, 16}; int h[4];
  for (int i = 3; i > 0; i--) { int j = r.de(i + 1); double q = w[i]; w[i] = w[j]; w[j] = q; }
  for (int i = 0; i < 4; i++) h[i] = H0[i] + r.de(H1[i]);
  if (r() < .5) for (int i = 0; i < 2; i++) { int q = h[i]; h[i] = h[3 - i]; h[3 - i] = q; }
  double x = 0; for (int i = 0; i < 4; i++) { int L = LON[i], k = 2 + (int)(r() * L * .5), o = (int)(r() * L); b[i] = {x * LARGEUR, w[i] * LARGEUR, h[i], L, eucl(k, L, o), -1, 0, false}; x += w[i]; }
  n = 0; fixe = -1;
}
void Moteur::pasSignal(double t) {
  Signal &c = sig; bool a = joue(2); double v = niv(), d = pas16(); if (!S.begaie) c.fixe = -1; else if (c.fixe < 0) c.fixe = c.n;
  int n = S.begaie ? c.fixe : c.n;
  for (int i = 0; i < 4; i++) {
    Bande &b = c.b[i];
    if (c.n % b.L == 0 && c.n) {
      double q0 = c.r(), q1 = c.r(), q2 = c.r(), q3 = c.r(); static const double M[5] = {.5, .75, 1.25, 1.5, 2};
      if (!S.fige && q0 < .3) { if (q1 < .6) b.p = eucl(2 + (int)(q2 * b.L * .55), b.L, (int)(q3 * b.L)); else b.h = (int)cl(arrondi(b.h * M[(int)(q2 * 5)]), 2, 64); }
    }
    int s = n % b.L; if (!(b.p >> s & 1) || ((s * 5 + i * 3) % 11) / 11.0 >= dens() + .25) continue;
    int k = S.begaie ? 3 : 1; double l = d * (1 + (s % 3 == 0)) * .62 * (1 + S.tx * .5) / k, f = 55 * b.h;
    if (a) for (int j = 0; j < k; j++) {
      double u = t + j * d / 3; if (!b.tenu) { note(N_SINUS, u, f, l, (f > 1500 ? .09 : f < 200 ? .4 : .22) * v); note(N_BRUIT, u, 200, .0014, .32 * v); }
      b.fin = u + l; b.ph += .25;
    }
  }
  double h = c.r(), z = c.r(), y = c.r(); if (h < S.bruit * .22 && !S.fige) { if (a) note(N_BRUIT, t, 3000, .03, .2 * v); c.b[(int)(z * 4)].ph = y; }
  c.n++;
}

/* ---------- 0. Ensemble ---------- */
void Ensemble::cree(Alea r) {
  double a = .3 + r() * .2, b = .34 + r() * .3; int k = r.de(4);
  const Zone D[4][3] = {
    {{0, 0, 1, a}, {0, a, b, 1 - a}, {b, a, 1 - b, 1 - a}}, {{0, 1 - a, 1, a}, {0, 0, b, 1 - a}, {b, 0, 1 - b, 1 - a}},
    {{0, 0, 1, a}, {0, a, 1, .62 - a * .5}, {0, .62 + a * .5, 1, .38 - a * .5}}, {{1 - b, 0, b, 1}, {0, 0, 1 - b, 1 - a}, {0, 1 - a, 1 - b, a}}};
  for (int i = 0; i < 3; i++) { const Zone &q = D[k][i]; z[i] = {q.x * LARGEUR, q.y * HAUTEUR, q.w * LARGEUR, q.h * HAUTEUR}; }
}

/* ---------- horloge ---------- */
void Moteur::charge(uint32_t num, double t) {
  S.num = num & 0xFFFFF; auto g = [&](int i) { return Alea{S.num * 31 + i}; };
  cod.cree(g(1)); tra.cree(g(2), t); sig.cree(g(3)); ens.cree(g(4)); forme.cree(g(5)); pr = hz = t; neuf = true;
}
void Moteur::avance(double lim) {
  while (pr < lim) {
    // la Trame avance jusqu’au pas, pour entendre la même partie que les deux autres
    if (hz < pr) { avanceTrame(hz, pr); hz = pr; }
    if (forme.n >= PAS_MORCEAU) { if (S.fige) forme.n = 0; else { suivant(pr); continue; } }
    pasCode(pr); pasSignal(pr); forme.n++; pr += pas16() / (1 + (S.vue == V_CODE ? S.tx * .5 : 0));
  }
  if (hz < lim) { avanceTrame(hz, lim); hz = lim; }
}

/* ---------- doigts ---------- */
void Moteur::pose(Doigt &p, double x, double y, double t, char *texte, int n) {
  if (n) texte[0] = 0;
  if (S.vue == V_ENSEMBLE) {
    if (p.couche < 0) { p.couche = 0; for (int i = 0; i < 3; i++) { const Zone &z = ens.z[i]; if (x >= z.x && x < z.x + z.w && y >= z.y && y < z.y + z.h) p.couche = i; } }
    const Zone &z = ens.z[p.couche]; x = cl((x - z.x) / z.w, 0, 1) * LARGEUR; y = cl((y - z.y) / z.h, 0, 1) * (p.couche ? HAUTEUR : HAUTEUR * HC);
  } else p.couche = S.vue - 1;
  if (p.couche == 0) {
    static const double YV[5] = {0, .13, .30, .48, .68}; int i = (int)cl(floor(x / LARGEUR * 16), 0, 15), v = 0; for (int j = 0; j < 5; j++) if (y / (HAUTEUR * HC) >= YV[j]) v = j;
    int k = i * 8 + v; if (k == p.cle) return; p.cle = k; if (p.val < 0) p.val = !cod.la(v, i);
    if (p.val) { cod.m[v] |= 1 << i; voix(v, t, i); } else cod.m[v] &= ~(1 << i);
  } else if (p.couche == 1) {
    tra.rap = RAP[(int)cl(floor(x / LARGEUR * 7), 0, 6)]; tra.k = 1 + (int)arrondi((1 - y / HAUTEUR) * 11);
    int e = (int)arrondi(ecart() * 10); snprintf(texte, n, "%d Hz + %d,%d Hz", (int)fTrame(), e / 10, e % 10);
  } else {
    int j = 3; for (int i = 3; i >= 0; i--) if (x < sig.b[i].x + sig.b[i].w) j = i;
    if (p.bande >= 0 && p.bande != j) sig.b[p.bande].tenu = false; p.bande = j;
    sig.b[j].tenu = true; sig.b[j].h = (int)cl(arrondi(2 * pow(32, 1 - y / HAUTEUR)), 2, 64); snprintf(texte, n, "%d Hz", 55 * sig.b[j].h);
  }
}
void Moteur::leve(Doigt &p) { if (p.bande >= 0) sig.b[p.bande].tenu = false; p = Doigt(); }
