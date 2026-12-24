#include "synthe.h"
#include <math.h>
#include <string.h>
#ifdef ARDUINO
#include <esp_attr.h>
#else
#define IRAM_ATTR
#endif

static float SIN[1025], DOUX[1025];
static inline float sinus(uint32_t ph) { uint32_t i = ph >> 22; float r = (ph & 0x3FFFFF) * (1.f / 4194304.f); return SIN[i] + (SIN[i + 1] - SIN[i]) * r; }
static inline uint32_t incr(float f) { return (uint32_t)(f * (4294967296.f / FE)); }

// Coefficients de la norme Web Audio, avec le facteur de qualité par défaut de 1 dB.
void Biquad::passeHaut(float f) {
  float w = 2 * (float)M_PI * f / FE, c = cosf(w), al = sinf(w) / (2 * powf(10, 1 / 20.f)), a0 = 1 + al;
  b0 = b2 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; a1 = -2 * c / a0; a2 = (1 - al) / a0; z1 = z2 = 0;
}

// Compresseur : seuil -10 dB, coude de 30 dB, rapport 12, comme le nœud de la page (réglages par défaut du navigateur).
float Synthe::courbe(float x) const { return x < seuil ? x : seuil + (1 - expf(-kn * (x - seuil))) / kn; }
void Synthe::demarre() {
  for (int i = 0; i <= 1024; i++) { SIN[i] = sinf(2 * (float)M_PI * i / 1024); DOUX[i] = tanhf(i / 256.f - 2) / tanhf(2) * .95f; }
  net.passeHaut(18); seuil = powf(10, -10 / 20.f);
  float lo = .1f, hi = 10000, x = 10, y = x * 1.001f;   // la pente vaut 1/12 au bout du coude, à +20 dB
  for (int i = 0; i < 40; i++) { kn = sqrtf(lo * hi); float p = 20 * log10f(courbe(y) / courbe(x)) / (20 * log10f(1.001f)); if (p < 1 / 12.f) hi = kn; else lo = kn; }
  appoint = powf(1 / courbe(1), .6f);
}

void Synthe::joue(const Note &o) {
  Voix *v = nullptr; for (auto &q : voix) if (q.libre) { v = &q; break; }
  if (!v) { perdues++; return; }
  double w = (o.t - maintenant()) * FE; v->attente = w > 0 ? (int)(w + .5) : 0;
  v->type = o.type; v->a = o.a; v->i = 0; v->ph = 0; v->bits = o.bits; v->env = 0; v->f = o.f; v->k = 1;
  double d = o.type == N_DONNEE ? o.d * 16 : o.d; v->fin = (int)(d * FE + .5); if (v->fin < 32) v->fin = 32;
  if (o.type == N_IMPULSION) { v->f = o.f * 3; v->k = powf(1 / 3.f, 1 / (.018f * FE)); v->tient = (int)(v->fin * .55); v->env = o.a; }
  else { v->tient = v->fin - FE / 1000; if (v->tient < 29) v->tient = 29; }     // attaque 0,5 ms, coupe 1 ms : sec
  if (v->fin <= v->tient) v->fin = v->tient + 1;
  v->pente = o.a / (v->fin - v->tient); v->inc = incr(v->f); if (o.type == N_BRUIT) v->q.passeHaut(o.f);
  v->libre = false;
}

void IRAM_ATTR Synthe::bloc(const Moteur &m, float *s) {
  float bus[BLOC]; memset(bus, 0, sizeof bus); memset(s, 0, BLOC * sizeof(float));
  // sons tenus : la Trame (deux sinus presque égaux) et les bandes tenues du Signal
  float f0 = (float)m.fTrame(), at = m.joue(1) ? .17f * (float)m.niv() : 0;
  for (int k = 0; k < 6; k++) {
    Tenu &o = tenus[k]; const Bande &b = m.sig.b[k < 2 ? 0 : k - 2];
    float f = k == 0 ? f0 : k == 1 ? f0 + (float)m.ecart() : 55.f * b.h, a = k < 2 ? at : b.tenu ? (b.h > 27 ? .08f : b.h < 4 ? .35f : .2f) : 0;
    if (a == 0 && o.g < 1e-5f) { o.g = 0; o.f = f; continue; }
    float df = 1 - expf(-BLOC / (.002f * FE)), da = 1 - expf(-BLOC / (.003f * FE)), g1 = o.g + (a - o.g) * da, pg = (g1 - o.g) / BLOC;
    o.f += (f - o.f) * df; uint32_t inc = incr(o.f); for (int i = 0; i < BLOC; i++) { bus[i] += sinus(o.ph) * o.g; o.ph += inc; o.g += pg; } o.g = g1;
  }
  // l’impulsion écarte les sons tenus pendant 200 ms
  int coup = -1; for (auto &v : voix) if (!v.libre && v.type == N_IMPULSION && !v.i && v.attente < BLOC && v.attente > coup) coup = v.attente;
  for (int i = 0; i < BLOC; i++) { if (i == coup) ecarte = .12f; s[i] = bus[i] * ecarte; if (ecarte < 1) ecarte += .88f / (.2f * FE); else ecarte = 1; }

  for (auto &v : voix) {
    if (v.libre) continue; if (v.attente >= BLOC) { v.attente -= BLOC; continue; }
    int i = v.attente; v.attente = 0; const float att = v.a / 24;
    for (; i < BLOC && v.i < v.fin; i++, v.i++) {
      if (v.i >= v.tient) { v.env -= v.pente; if (v.env < 0) v.env = 0; } else if (v.i < 24 && v.type != N_IMPULSION) v.env += att;
      float x;
      if (v.type == N_BRUIT) { graine ^= graine << 13; graine ^= graine >> 17; graine ^= graine << 5; x = v.q((int32_t)graine * (1.f / 2147483648.f)); }
      else {
        if (v.type == N_IMPULSION) { if (v.i < 864) { v.f *= v.k; v.inc = incr(v.f); } }
        else if (v.type == N_DONNEE && v.i % 16 == 0) v.inc = incr(v.bits >> (v.i * 16 / v.fin) & 1 ? 1200 : 2200);
        x = sinus(v.ph); v.ph += v.inc;
      }
      s[i] += x * v.env;
    }
    if (v.i >= v.fin) v.libre = true;
  }

  // sortie : volume, coupe-bas à 18 Hz, compresseur, limite douce
  float vise = powf((float)m.S.vol, 1.5f) * 1.4f;
  for (int j = 0; j < BLOC; j += 16) {
    float p = 0; for (int i = j; i < j + 16; i++) { volume += (vise - volume) * .0026f; s[i] = net(s[i] * volume); float a = fabsf(s[i]); if (a > p) p = a; }
    env += (p - env) * (p > env ? .283f : .0055f);            // montée 1 ms, retombée 60 ms
    float g1 = (env > seuil ? courbe(env) / env : 1) * appoint * .36f, pg = (g1 - gain) / 16;
    for (int i = j; i < j + 16; i++) { gain += pg; float x = s[i] * gain * 512 + 512; if (x < 0) x = 0; if (x > 1023.9f) x = 1023.9f; int k = (int)x; s[i] = DOUX[k] + (DOUX[k + 1] - DOUX[k]) * (x - k); }
  }
  n += BLOC;
}
