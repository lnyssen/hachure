// Hachure – le moteur : partition, forme longue, trois couches.
// Portage fidèle de web/couches.js. Aucun appel à la carte : ce fichier compile aussi sur ordinateur,
// où firmware/essais/essais.sh vérifie qu’il joue les mêmes notes que la page.
#pragma once
#include <stdint.h>

constexpr int LARGEUR = 410, HAUTEUR = 502;
constexpr double HC = .72;                       // part de l’écran prise par la mesure en cours, dans Code
constexpr int PAS_MORCEAU = 1536;                // 12 parties de 8 mesures de 16 pas

enum Vue : uint8_t { V_ENSEMBLE, V_CODE, V_TRAME, V_SIGNAL, NB_VUES };

struct Reglages {
  uint32_t num = 0; uint8_t vue = V_ENSEMBLE;
  double tempo = 120, dens = .6, bruit = .15, vol = .55;
  bool fige = false, begaie = false;
  double tx = 0, ty = 0;                         // inclinaison, de -1 à 1
};

// mulberry32, le même que dans web/etat.js
struct Alea { uint32_t s = 0; double operator()(); int de(int n) { return (int)((*this)() * n); } };
uint32_t melange(uint32_t n);

enum TypeNote : uint8_t { N_SINUS, N_BRUIT, N_BANDE, N_IMPULSION, N_DONNEE };
struct Note { TypeNote type; double t, f, d, a; uint16_t bits; };
using Puits = void (*)(const Note &);

struct Doigt { int8_t couche = -1, bande = -1, val = -1; int cle = -1; };

struct Partie { double e; bool c[3]; bool coupe; };
struct Forme { Partie p[12]; int n; void cree(Alea r); const Partie &part() const { return p[(n / 128) % 12]; } };

struct Code {
  Alea r; int regle; double f, aigu, clicF, clicD, bruF, impD; int acc[4];
  uint16_t m[5]; uint8_t hist[14][16]; int i, n, fixe; double d;
  bool la(int v, int k) const { return m[v] >> k & 1; }
  void cree(Alea a); void engendre(uint8_t *mots, const Reglages &S);
};
struct Trame { Alea r; int genre, k, n, P; double rap, ang, ph, cx, cy, vt; void cree(Alea a, double t); };
struct Bande { double x, w; int h, L; uint16_t p; double fin, ph; bool tenu; };
struct Signal { Alea r; Bande b[4]; int n, fixe; void cree(Alea a); };
struct Zone { double x, y, w, h; };
struct Ensemble { Zone z[3]; void cree(Alea r); };

struct Moteur {
  Reglages S; Forme forme; Code cod; Trame tra; Signal sig; Ensemble ens;
  Puits puits = nullptr; bool neuf = false;      // neuf : un morceau vient de commencer
  double pr = 0, hz = 0; int doigts = 0;         // doigts posés : la Trame attend pour muter

  void charge(uint32_t num, double t);
  void suivant(double t) { charge(melange(S.num + 1), t); }
  void avance(double lim);                       // programme tout ce qui sonne avant lim

  double pas16() const { return 60 / S.tempo / 4; }
  bool la(int k) const { return S.vue == V_ENSEMBLE ? forme.part().c[k] : S.vue == k + 1; }
  bool coupe() const { return forme.n % 128 >= 124 && forme.part().coupe && !S.fige; }
  bool joue(int k) const { return la(k) && !coupe(); }
  double niv() const { return S.vue == V_ENSEMBLE ? .72 : 1; }
  double dens() const;
  double ecart() const;                          // battements par seconde de la Trame
  double fTrame() const { return 55 * tra.k; }
  static bool seuil(int v, int i, double d, double ty);

  // doigts : x de 0 à 410, y de 0 à 502, sur l’écran entier ; texte reçoit « 440 Hz » ou reste vide
  void pose(Doigt &p, double x, double y, double t, char *texte, int n);
  void leve(Doigt &p);
private:
  void note(TypeNote k, double t, double f, double d, double a, uint16_t bits = 0) { if (puits) puits({k, t, f, d, a, bits}); }
  void voix(int v, double t, int i); void pasCode(double t); void pasSignal(double t); void tour(double t); void avanceTrame(double t0, double t1);
};
