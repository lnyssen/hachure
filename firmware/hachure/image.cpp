#include "image.h"
#include "pile.h"
#include "police.h"
#include <math.h>
#include <string.h>

static const float HV[5] = {.13f, .17f, .18f, .2f, .32f}, YV[5] = {0, .13f, .30f, .48f, .68f}, HC_ = (float)(HAUTEUR * HC);
static float borne(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

// Un trait horizontal de x0 à x1 (positions fractionnaires), couverture c de 0 à 1, blanc ou noir.
static void trait(uint8_t *l, float x0, float x1, float c, bool blanc, int c0, int c1) {
  if (c <= 0) return; if (c > 1) c = 1; if (x0 < c0) x0 = c0; if (x1 > c1) x1 = c1; if (x1 <= x0) return;
  int a = (int)x0, b = (int)ceilf(x1); auto pose = [&](int i, float k) { float v = l[i]; l[i] = (uint8_t)(v + ((blanc ? 255 : 0) - v) * k + .5f); };
  if (b - a == 1) { pose(a, (x1 - x0) * c); return; }
  pose(a, (a + 1 - x0) * c); pose(b - 1, (x1 - (b - 1)) * c);
  if (c > .996f) { if (b - a > 2) memset(l + a + 1, blanc ? 255 : 0, b - a - 2); } else for (int i = a + 1; i < b - 1; i++) pose(i, c);
}

void Image::prepare(double t) {
  const Trame &c = m.tra; float e = (float)((t - c.vt) * m.ecart()); e = e < 0 ? 0 : e - floorf(e); float an = (float)(c.ang + m.S.ty * .25);
  g[0] = {(float)c.P, 0, 0, (float)c.cx, (float)c.cy, {}}; g[1] = {(float)(c.P * (.984 - .006 * c.rap)), e, an, (float)c.cx + an * 260, (float)c.cy + an * 160, {}};
  for (auto &q : g) for (int i = 0; i < 1024; i++) {    // couverture d’un pixel selon sa place dans la période
    float f = i / 1024.f; if (f > .75f) f -= 1; q.cov[i] = (uint8_t)(255 * borne((.25f - fabsf(f - .25f)) * q.P + .5f, 0, 1));
  }
  float dt = avant < 0 ? 0 : (float)(t - avant); avant = t; glisse += dt * (float)m.S.ty * 2; glisse -= floorf(glisse);
  for (int i = 0; i < 4; i++) {
    const Bande &b = m.sig.b[i]; double v = b.ph + (b.tenu ? t * 1.2 : 0) + glisse; bph[i] = (float)(v - floor(v));
    bP[i] = 192.f / b.h; bE[i] = b.tenu || t < b.fin ? bP[i] / 2 : fminf(1.4f, bP[i] * .22f);
  }
  if (m.S.vue == V_PHASE) phase(t);
  motL = 0; for (const char *p = mot; *p; p++) motL += GLYPHES[(uint8_t)*p - 32].av;
}

void Image::phase(double t) {                        // tout se joue sur trois lignes, recopiées ensuite
  static const float U[4][5] = {{0}, {0, .5f}, {0, .3f, .6f}, {0, .18f, .36f, .54f, .72f}}, E[4] = {.8f, .3f, .15f, .08f}; static const int N[4] = {1, 2, 3, 5};
  const Phase &c = m.pha; const int8_t *p = t < c.neuf ? c.pv : c.p; const float w = (float)LARGEUR / c.L; const double dens = m.dens(), u = (t - c.t) / c.d, ph = c.a + (c.b - c.a) * (u < 0 ? 0 : u > 1 ? 1 : u);
  for (int b = 0; b < 2; b++) {
    uint8_t *l = rang[b * 2]; memset(l, 0, LARGEUR);
    for (int i = 0; i < c.L; i++) {
      int q = p[i]; if (q < 0 || !Moteur::seuilPhase(q, i, dens, m.S.ty)) continue; bool ec = false; for (auto &e : c.eclat[b]) if (e.i == i && t >= e.t && t < e.t + .07) ec = true;
      double x = i - (b ? ph : 0); x -= floor(x / c.L) * c.L; float x0 = (float)x * w;
      for (int j = 0; j < (ec ? 1 : N[q]); j++) { int a = (int)(x0 + U[q][j] * w + .5f), z = (int)(x0 + (ec ? .98f : U[q][j] + E[q]) * w + .5f); for (int k = a; k < z; k++) l[k < LARGEUR ? k : k - LARGEUR] = 255; }
    }
  }
  uint8_t f = t >= c.fond && t < c.fondFin ? 255 : 0; for (int i = 0; i < LARGEUR; i++) rang[1][i] = rang[0][i] ^ rang[2][i] ^ f;
}

void Image::code(int y, uint8_t *l, float ox, float sx, float oy, float sy, int c0, int c1, bool passe) {
  static const float T0[5][6] = {{11.8f}, {6, 17}, {3, 6.7f, 10.4f, 14.1f, 17.8f, 21.5f}, {4, 15}, {3}}, TE[5] = {2, 1.4f, 1.5f, 6, 19.6f}; static const int TN[5] = {1, 2, 6, 2, 1};
  static const float B0[5] = {1, 5, 8, 14, 16}, BE[5] = {1.5f, 1.5f, 4, 3, 9};
  const Code &c = m.cod; const float w = LARGEUR / 16.f, y0 = (y - oy) / sy, y1 = (y + 1 - oy) / sy;
  auto haut = [&](float a, float h) { float b = fminf(y1, a + h) - fmaxf(y0, a); return b > 0 ? b * sy : 0; };
  auto rect = [&](float x, float e, float k, bool blanc) { trait(l, ox + x * sx, ox + (x + e) * sx, k, blanc, c0, c1); };
  if (c.i >= 0) rect(c.i * w, w, haut(0, HC_), true);
  for (int v = 0; v < 5; v++) {
    float yv = YV[v] * HC_, k = HV[v] * HC_ - 3, h = haut(yv, k), p = haut(yv + k / 2 - 3, 6); if (h <= 0) continue;
    for (int i = 0; i < 16; i++) if (c.la(v, i)) {
      bool bl = i != c.i; float x = i * w;
      if (!Moteur::seuil(v, i, c.d, m.S.ty)) rect(x + w / 2 - .5f, 1, p, bl); else for (int j = 0; j < TN[v]; j++) rect(x + T0[v][j], TE[v], h, bl);
    }
  }
  if (!passe || y1 < HC_) return;                    // dessous : les mesures passées
  float yh = HC_ + 8; for (int j = 0; j < 14; j++) {
    float e = fmaxf(3, 18 - j * 1.7f), h = haut(yh, e); yh += e + 2.5f; if (h <= 0) continue;
    for (int i = 0; i < 16; i++) for (int v = 0; v < 5; v++) if (c.hist[j][i] >> v & 1) rect(i * w + B0[v], BE[v], h, true);
  }
}

void Image::trame(int y, uint8_t *l, float ox, float oy, int c0, int c1) {
  const int genre = m.tra.genre; uint32_t ph[2]; int32_t pas[2]; const float Y = y + .5f - oy, X = c0 + .5f - ox;
  if (genre < 2) {
    for (int k = 0; k < 2; k++) {
      const Grille &q = g[k]; float co = cosf(q.a), si = sinf(q.a), dx = genre ? -si : co, dy = genre ? co : si;
      float u = ((X - LARGEUR / 2.f) * dx + (Y - HAUTEUR / 2.f) * dy) / q.P - q.d; ph[k] = (uint32_t)(int64_t)((u - floorf(u)) * 4294967040.f); pas[k] = (int32_t)(dx / q.P * 4294967296.f);
    }
    uint32_t p0 = ph[0], p1 = ph[1]; const uint8_t *t0 = g[0].cov, *t1 = g[1].cov;
    for (int x = c0; x < c1; x++) { int a = t0[p0 >> 22], b = t1[p1 >> 22]; l[x] = a + b - (a * b * 2 + 254) / 255; p0 += pas[0]; p1 += pas[1]; }
    return;
  }
  // cercles : le rayon exact tous les 4 pixels, en ligne droite entre les deux (moins de 0,1 pixel d’écart hors du centre)
  for (int k = 0; k < 2; k++) {
    const Grille &q = g[k]; const float dy = Y - q.cy, e = 1024 / q.P, d = (.25f - q.d + 4) * 1024; const uint8_t *t = q.cov;
    auto rayon = [&](int x) { float dx = x + .5f - ox - q.cx; return sqrtf(dx * dx + dy * dy); };
    float r0 = rayon(c0); for (int x = c0; x < c1; x += 4) {
      float r1 = rayon(x + 4), pr = (r1 - r0) * .25f; bool pres = r0 < 24; int n = c1 - x < 4 ? c1 - x : 4;
      for (int i = 0; i < n; i++) { int b = t[(int)((pres ? rayon(x + i) : r0 + pr * i) * e + d) & 1023]; if (!k) l[x + i] = b; else { int a = l[x + i]; l[x + i] = a + b - (a * b * 2 + 254) / 255; } }
      r0 = r1;
    }
  }
}

void Image::signal(int y, uint8_t *l, float ox, float sx, float oy, int c0, int c1) {
  for (int i = 0; i < 4; i++) {
    const float P = bP[i], e = bE[i]; auto F = [&](float v) { v = v / P - bph[i] + 1; float n = floorf(v); return n * e + fminf((v - n) * P, e); };
    float x = (float)m.sig.b[i].x, w = (float)m.sig.b[i].w; trait(l, ox + (x + 1) * sx, ox + (x + w - 1) * sx, F(y + 1 - oy) - F(y - oy), true, c0, c1);
  }
}

void Image::ligne(int y, uint8_t *l) {
  if (m.S.vue == V_PHASE) memcpy(l, rang[y < 181 ? 0 : y < 321 ? 1 : 2], LARGEUR); else memset(l, 0, LARGEUR);
  if (m.S.vue == V_CODE) code(y, l, 0, 1, 0, 1, 0, LARGEUR, true);
  else if (m.S.vue == V_TRAME) trame(y, l, 0, 0, 0, LARGEUR);
  else if (m.S.vue == V_SIGNAL) signal(y, l, 0, 1, 0, 0, LARGEUR);
  else if (m.S.vue == V_ENSEMBLE) for (int i = 0; i < 3; i++) {
    const Zone &z = m.ens.z[i]; float x = (float)z.x, zy = (float)z.y, w = (float)z.w, h = (float)z.h;
    int c0 = (int)(x + 2), c1 = (int)(x + w - 1); if (!m.forme.part().c[i] || y < (int)(zy + 2) || y >= (int)(zy + h - 1)) continue;
    if (i == 0) code(y, l, x, w / LARGEUR, zy, h / HC_, c0, c1, false);
    else if (i == 1) trame(y, l, x + w / 2 - LARGEUR / 2.f, zy + h / 2 - HAUTEUR / 2.f, c0, c1);
    else signal(y, l, x, w / LARGEUR, zy, c0, c1);
  }
  pile(y, l, batt, charge);
  if (motL && y >= 58 && y < 120) {                   // le mot, noir sur blanc, dans une marge noire
    int w = motL + 32, x0 = (LARGEUR - w) / 2; memset(l + x0 - 8, 0, w + 16); if (y < 66 || y >= 112) return; memset(l + x0, 255, w);
    int x = x0 + 16, yy = y - 76; if (yy < 0 || yy >= POLICE_H) return;
    for (const char *p = mot; *p; p++) { const Glyphe &c = GLYPHES[(uint8_t)*p - 32]; for (int i = 0; i < c.l; i++) { int a = ENCRE[c.o + yy * c.l + i]; if (a) l[x + c.dx + i] = 255 - a; } x += c.av; }
  }
}
