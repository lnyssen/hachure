// Hachure – instrument génératif en noir et blanc. Ce fichier relie le moteur à la carte.
// Cœur 0 : le son, puis les doigts, les boutons et l’inclinaison. Cœur 1 : l’image.
//
// Bouton du haut : appui bref = nouveau morceau, appui long = écran suivant,
//                  tenu en glissant un doigt = volume (de bas en haut) et densité (de gauche à droite).
// Bouton du bas :  appui bref = arrêter et devenir une montre, tenu = bégayer, avec le bouton du haut = figer ou reprendre.
// Montre :         le bas montre l’heure 8 secondes, le haut relance l’instrument où il en était. Entre deux, sommeil profond.
#include <Arduino.h>
#include <type_traits>
#include <utility>
#include <Wire.h>
#include <Arduino_GFX_Library.h>
#include <SensorPCF85063.hpp>
#include <SensorQMI8658.hpp>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <sys/time.h>
#include <time.h>
#define XPOWERS_CHIP_AXP2101
#include <XPowersLib.h>
#include <driver/i2s_std.h>
#include "broches.h"
#include "cadran.h"
#include "image.h"
#include "synthe.h"
extern "C" {
#include "es8311.h"
}

static Moteur moteur; static Synthe synthe; static Image image;
static SemaphoreHandle_t verrou;                       // protège moteur, synthe et le mot
struct Verrou { Verrou() { xSemaphoreTake(verrou, portMAX_DELAY); } ~Verrou() { xSemaphoreGive(verrou); } };
static char mot[32] = ""; static uint32_t motFin = 0;
static const char *const NOM[] = {"Ensemble", "Code", "Trame", "Signal", "Phase"};
static void dire(const char *t, uint32_t ms = 1400) { strlcpy(mot, t, sizeof mot); motFin = millis() + ms; }

// ---------- ce qui survit au sommeil et au redémarrage : le mode, et le morceau là où il s’est arrêté ----------
static_assert(std::is_trivially_copyable<Moteur>::value, "le moteur se garde octet par octet");
struct Garde { uint32_t version, somme; bool montre; double heure; uint8_t moteur[sizeof(Moteur)]; };
RTC_NOINIT_ATTR static Garde garde;
static uint32_t somme(const char *p, size_t n) { uint32_t h = 2166136261u; while (n--) h = (h ^ (uint8_t)*p++) * 16777619u; return h; }
static const char FABRIQUE[] = __DATE__ __TIME__;        // une autre version du programme ne relit pas l’ancien état
static uint32_t sommeGarde() { return somme((const char *)&garde.montre, sizeof garde - offsetof(Garde, montre)); }
static bool gardeOk() { return garde.version == somme(FABRIQUE, sizeof FABRIQUE) && garde.somme == sommeGarde(); }
static void range(bool montre) { garde.montre = montre; garde.version = somme(FABRIQUE, sizeof FABRIQUE); garde.somme = sommeGarde(); }
static volatile bool arret = false, tu = false;          // arrêt demandé ; le son s’est tu

// ---------- son ----------
static i2s_chan_handle_t sortie = nullptr; static bool sonOk = false;
static volatile uint32_t blocPire = 0, imageMs = 0;    // mesures écrites sur le port série
static bool sonDemarre() {
  pinMode(AMPLI, OUTPUT); digitalWrite(AMPLI, LOW);
  i2s_chan_config_t c = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER); c.dma_desc_num = 4; c.dma_frame_num = BLOC; c.auto_clear = true;   // 11 ms de réserve
  if (i2s_new_channel(&c, &sortie, nullptr) != ESP_OK) return false;
  i2s_std_config_t s = {};
  s.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(FE); s.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
  s.gpio_cfg.mclk = (gpio_num_t)I2S_MCLK; s.gpio_cfg.bclk = (gpio_num_t)I2S_BCLK; s.gpio_cfg.ws = (gpio_num_t)I2S_LRCK; s.gpio_cfg.dout = (gpio_num_t)I2S_DOUT; s.gpio_cfg.din = I2S_GPIO_UNUSED;
  if (i2s_channel_init_std_mode(sortie, &s) != ESP_OK || i2s_channel_enable(sortie) != ESP_OK) return false;
  es8311_handle_t es = es8311_create(0, ES8311_ADDRRES_0); if (!es) return false;   // le codec se règle horloge en marche
  const es8311_clock_config_t h = {false, false, true, FE * 256, FE};
  if (es8311_init(es, &h, ES8311_RESOLUTION_16, ES8311_RESOLUTION_16) != ESP_OK) return false;
  return es8311_voice_volume_set(es, 75, nullptr) == ESP_OK;
}
static void tacheSon(void *) {
  static float b[BLOC]; static int16_t s[BLOC * 2]; int muet = 40; size_t ecrit;
  auto envoie = [&] { if (!sonOk || i2s_channel_write(sortie, s, sizeof s, &ecrit, portMAX_DELAY) != ESP_OK) vTaskDelay(pdMS_TO_TICKS(3)); };   // sans codec, l’image continue
  for (;;) {
    uint32_t t0 = micros();
    if (tu) { memset(s, 0, sizeof s); envoie(); continue; }
    { Verrou v; moteur.avance(synthe.maintenant() + (double)BLOC / FE); synthe.bloc(moteur, b); }
    uint32_t d = micros() - t0; if (d > blocPire) blocPire = d;
    const bool fin = arret;                                 // arrêt : un dernier bloc en fondu
    for (int i = 0; i < BLOC; i++) s[2 * i] = s[2 * i + 1] = muet ? 0 : (int16_t)(b[i] * 32000 * (fin ? 1 - (i + 1.f) / BLOC : 1));
    if (fin) { envoie(); tu = true; continue; }
    if (muet && !--muet) digitalWrite(AMPLI, HIGH);      // l’ampli s’ouvre sur du silence
    envoie();
  }
}

// ---------- doigts : FT3168, deux au plus ----------
static bool hautTenu = false, hautServi = false;         // le bouton du haut est tenu ; il a servi à autre chose
struct Contact { bool la = false; int x, y, x0, y0; uint32_t vu = 0, t0 = 0; bool bouge = false; double vol0, dens0; bool regle = false; Doigt d; };
static Contact contacts[2];
static void pose(Contact &c, int x, int y) {
  Verrou v; bool neuf = !c.la; if (neuf) { c.la = true; c.t0 = millis(); c.bouge = false; c.x0 = x; c.y0 = y; c.regle = hautTenu; c.vol0 = moteur.S.vol; c.dens0 = moteur.S.dens; c.d = Doigt(); } else if (x == c.x && y == c.y) return;
  c.x = x; c.y = y; char t[32] = "";
  if (c.regle) {
    int dx = x - c.x0, dy = c.y0 - y; hautServi = true; if (!c.bouge && max(abs(dx), abs(dy)) < 12) return; c.bouge = true;
    if (abs(dy) >= abs(dx)) { moteur.S.vol = constrain(c.vol0 + dy / 400., 0., 1.); snprintf(t, sizeof t, "Volume %d %%", (int)lround(moteur.S.vol * 100)); }
    else { moteur.S.dens = constrain(c.dens0 + dx / 320., 0., 1.); snprintf(t, sizeof t, "Densit\x7f %d %%", (int)lround(moteur.S.dens * 100)); }
  } else { if (neuf) moteur.doigts++; moteur.pose(c.d, x, y, synthe.maintenant(), t, sizeof t); }
  if (t[0]) dire(t);
}
static void leve(Contact &c) {
  if (!c.la) return; Verrou v; c.la = false; if (!c.regle) { moteur.leve(c.d); moteur.doigts--; return; }
  if (c.bouge) return; static Battue battue;             // bouton du haut tenu, doigt tapé sans glisser : on bat le tempo
  double b = battue.coup(c.t0); if (b) moteur.S.tempo = b; char t[16]; snprintf(t, sizeof t, "Tempo %d", (int)lround(moteur.S.tempo)); dire(t);
}
static void doigts() {
  uint8_t r[11]; Wire.beginTransmission(TP_ADRESSE); Wire.write(0x02);
  bool ok = Wire.endTransmission(false) == 0 && Wire.requestFrom(TP_ADRESSE, 11) == 11; if (ok) for (auto &q : r) q = Wire.read();
  uint32_t t = millis(); int n = ok ? min(r[0] & 15, 2) : 0;
  // chaque point garde son numéro (4 bits hauts de Y) tant que le doigt reste posé ; deuxième point : à vérifier sur la carte
  for (int i = 0; i < n; i++) { const uint8_t *p = r + 1 + i * 6; int id = p[2] >> 4 & 1; contacts[id].vu = t; pose(contacts[id], min((p[0] & 15) << 8 | p[1], LARGEUR - 1), min((p[2] & 15) << 8 | p[3], HAUTEUR - 1)); }
  for (auto &c : contacts) if (c.la && t - c.vu > 40) leve(c);   // une lecture manquée ne coupe pas un geste
}
static void leveTout() { for (auto &c : contacts) leve(c); }

// ---------- arrêt : le morceau est rangé, puis la carte redémarre en montre, sans rien d’allumé d’autre ----------
static void arrete() {
  leveTout(); arret = true; for (int i = 0; i < 100 && !tu; i++) delay(2);
  delay(15); digitalWrite(AMPLI, LOW);
  xSemaphoreTake(verrou, portMAX_DELAY);
  moteur.S.begaie = false; moteur.S.tx = moteur.S.ty = 0; moteur.doigts = 0; memcpy(garde.moteur, &moteur, sizeof moteur); garde.heure = synthe.maintenant(); range(true);
  Serial.println("arrêt : montre"); Serial.flush(); esp_restart();
}

// ---------- boutons ----------
static void boutons() {
  static uint32_t hautDepuis = 0, basDepuis = 0; static bool basTenu = false, tenuAuDepart = true;
  bool haut = digitalRead(BOUTON_HAUT) == LOW, bas = digitalRead(BOUTON_BAS) == HIGH; uint32_t t = millis(); static uint32_t change = 0;
  if (tenuAuDepart) { if (haut || bas) return; tenuAuDepart = false; }        // le doigt qui vient d’allumer la carte ne compte pas
  if (t - change < 25) return;                                               // rebonds
  if (haut != hautTenu) {
    change = t; hautTenu = haut;
    if (haut) { hautDepuis = t; hautServi = false; }
    else if (!hautServi) { leveTout(); Verrou v; moteur.suivant(synthe.maintenant()); }
  } else if (haut && !hautServi && t - hautDepuis > 600) {
    hautServi = true; leveTout(); Verrou v; moteur.S.vue = (moteur.S.vue + 1) % NB_VUES; dire(NOM[moteur.S.vue]);
  }
  static bool deux = false;                                                  // les deux boutons ensemble
  if (bas != basTenu) {
    change = t; basTenu = bas;
    if (bas) { basDepuis = t; deux = hautTenu; if (deux) hautServi = true; return; }
    if (!moteur.S.begaie && !deux) { arrete(); return; }
    Verrou v;
    if (moteur.S.begaie) moteur.S.begaie = false;
    else { moteur.S.fige = !moteur.S.fige; dire(moteur.S.fige ? "Fig\x7f" : "Reprise"); }
  } else if (bas && !deux && !moteur.S.begaie && t - basDepuis > 350) { Verrou v; moteur.S.begaie = true; }
}

// ---------- inclinaison : écart avec la position habituelle, qui se recale lentement ----------
static SensorQMI8658 imu; static bool imuOk = false;
static void incline() {
  static uint32_t avant = 0; static float rx, ry; static int n = 0; uint32_t t = millis(); if (!imuOk || t - avant < 20) return; avant = t;
  float ax, ay, az; if (!imu.getAccelerometer(ax, ay, az)) return;
  float x = INCLINE_X(ax, ay), y = INCLINE_Y(ax, ay); if (n < 25) { n++; rx += (x - rx) / n; ry += (y - ry) / n; return; }
  rx += (x - rx) * .001f; ry += (y - ry) * .001f;           // environ 20 secondes
  auto sec = [](float v) { v /= .57f; float a = fabsf(v) - .12f; return a <= 0 ? 0.f : copysignf(min(a / .88f, 1.f), v); };   // 35 degrés = maximum, zone morte au centre
  Verrou v; moteur.S.tx += (sec(x - rx) - moteur.S.tx) * .2; moteur.S.ty += (sec(y - ry) - moteur.S.ty) * .2;
  if (fabs(moteur.S.tx) < .002) moteur.S.tx = 0; if (fabs(moteur.S.ty) < .002) moteur.S.ty = 0;
}
// ---------- batterie : calculée depuis la tension, comme pour la montre Lo-Res (la jauge de l’AXP2101 se trompe hors charge) ----------
static XPowersPMU pmu; static bool pmuOk = false; static volatile int batt = -1; static volatile bool charge = false, enCharge = false; static volatile int tension = 0, jauge = -1;
struct Memoire { int32_t p, verif; }; RTC_NOINIT_ATTR static Memoire memoire;   // le dernier chiffre survit au sommeil
static int pourcent(int mv) {
  static const int16_t T[][2] = {{4150, 100}, {4080, 95}, {4000, 88}, {3950, 80}, {3900, 72}, {3850, 63}, {3800, 53}, {3760, 43}, {3730, 35}, {3700, 27}, {3680, 20}, {3650, 14}, {3600, 8}, {3500, 3}, {3400, 0}};
  if (mv >= T[0][0]) return 100;
  for (int i = 1; i < 15; i++) if (mv >= T[i][0]) return T[i][1] + (T[i - 1][1] - T[i][1]) * (mv - T[i][0]) / (T[i - 1][0] - T[i][0]);
  return 0;
}
static void batterie(int chute) {                         // chute : ce que la carte allumée retire à la tension, en mV (estimé, pas mesuré)
  static uint32_t dernier = 0; static float moyenne = 0; static int base = -1, jauge0 = 0; uint32_t t = millis();
  if (!pmuOk || (dernier && t - dernier < (batt < 0 ? 200 : 5000))) return; dernier = t;
  bool cable = pmu.isVbusIn(), change = cable != charge || !moyenne; int mv = pmu.getBattVoltage(), p; if (mv < 3000 || mv > 4500) return;
  if (change) { int s = mv, n = 1; for (int i = 0; i < 4; i++) { delay(5); int v = pmu.getBattVoltage(); if (v >= 3000 && v <= 4500) { s += v; n++; } } moyenne = (float)s / n; }
  else moyenne += (mv - moyenne) / 12;                    // environ une minute
  int garde = memoire.verif == ~memoire.p && memoire.p >= 0 && memoire.p <= 100 ? memoire.p : -1;
  if (cable) {                                            // en charge, la tension ment : dernier chiffre connu, plus ce que la jauge a gagné
    int j = pmu.getBatteryPercent(); if (base < 0) { base = garde >= 0 ? garde : max(j, 0); jauge0 = j; }
    p = pmu.isCharging() ? min(base + max(0, j - jauge0), 99) : garde >= 99 || mv >= 4100 ? 100 : base;
  } else { base = -1; p = pourcent((int)moyenne + chute); if (garde >= 0 && p > garde && p < garde + 10) p = garde; }   // sans chargeur, elle ne remonte pas pour un frémissement
  tension = mv; jauge = pmu.getBatteryPercent(); enCharge = pmu.isCharging(); memoire.p = p; memoire.verif = ~p; batt = p; charge = cable;
}
static void tacheGestes(void *) { for (;;) { boutons(); doigts(); incline(); batterie(60); vTaskDelay(pdMS_TO_TICKS(6)); } }

// ---------- écran ----------
static Arduino_DataBus *bus; static Arduino_CO5300 *dalle;
constexpr int BANDE = 8; static uint16_t *paquet; static uint32_t empreinte[HAUTEUR / BANDE + 1]; static uint16_t GRIS[256];
template <class F> static void envoieImage(F ligne) {
  static uint8_t l[LARGEUR + 2] __attribute__((aligned(4)));
  for (int y = 0, k = 0; y < HAUTEUR; y += BANDE, k++) {     // par bandes de 8 lignes : seules celles qui ont changé partent
    int h = min(BANDE, HAUTEUR - y); uint32_t e = 2166136261u; uint16_t *p = paquet;
    for (int j = 0; j < h; j++) { ligne(y + j, l); for (int i = 0; i < LARGEUR; i++) *p++ = GRIS[l[i]]; const uint32_t *m = (const uint32_t *)l; for (int i = 0; i < (LARGEUR + 2) / 4; i++) e = (e ^ m[i]) * 16777619u; }
    if (e == empreinte[k]) continue; empreinte[k] = e;
    dalle->startWrite(); dalle->writeAddrWindow(0, y, LARGEUR, h); bus->writeBytes((uint8_t *)paquet, LARGEUR * h * 2); dalle->endWrite();
  }
}
static void dessine() {
  image.batt = batt; image.charge = charge;
  { Verrou v; image.m = moteur; if (moteur.neuf) { moteur.neuf = false; char t[8]; snprintf(t, sizeof t, "%05X", (unsigned)moteur.S.num); dire(t, 2000); } if ((int32_t)(motFin - millis()) > 0) strcpy(image.mot, mot); else image.mot[0] = 0; }
  image.prepare(synthe.maintenant()); envoieImage([](int y, uint8_t *l) { image.ligne(y, l); });
}
static bool ecranDemarre() {
  bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3);
  dalle = new Arduino_CO5300(bus, LCD_RESET, 0, LARGEUR, HAUTEUR, LCD_COLONNE, 0, 0, 0);
  bool ok = dalle->begin(); dalle->fillScreen(0); dalle->setBrightness(200);
  paquet = (uint16_t *)heap_caps_aligned_alloc(16, LARGEUR * BANDE * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  for (int i = 0; i < 256; i++) { uint16_t c = (i >> 3) << 11 | (i >> 2) << 5 | i >> 3; GRIS[i] = c >> 8 | c << 8; }
  return ok && paquet;
}

// ---------- montre ----------
static SensorPCF85063 horloge; static bool horlogeOk = false;
static void ecrit(uint8_t adr, uint8_t reg, uint8_t v) { Wire.beginTransmission(adr); Wire.write(reg); Wire.write(v); Wire.endTransmission(); }
static void lisHeure() {                                  // l’horloge de la carte garde l’heure UTC, comme pour la montre Lo-Res
  if (!horlogeOk) return; RTC_DateTime d = horloge.getDateTime(); if (d.getYear() < 2026) return;
  struct tm g = {}; g.tm_year = d.getYear() - 1900; g.tm_mon = d.getMonth() - 1; g.tm_mday = d.getDay(); g.tm_hour = d.getHour(); g.tm_min = d.getMinute(); g.tm_sec = d.getSecond();
  setenv("TZ", "UTC0", 1); tzset(); struct timeval v = {mktime(&g), 0}; settimeofday(&v, nullptr);
}
static void ordres() {                                    // port série : « T1798119000 » règle l’heure (secondes depuis 1970), « ? » la donne
  static char o[16]; static int n = 0;
  while (Serial.available()) {
    char c = Serial.read(); if (c != '\n' && c != '\r') { if (n < 15) o[n++] = c; continue; } o[n] = 0; n = 0; if (!o[0]) continue;
    time_t t = o[0] == 'T' ? atoll(o + 1) : 0;
    if (t > 1767225600) { struct timeval v = {t, 0}; settimeofday(&v, nullptr); struct tm g; gmtime_r(&t, &g); if (horlogeOk) horloge.setDateTime(RTC_DateTime(g)); }
    time_t u = time(nullptr); struct tm l; localtime_r(&u, &l); Serial.printf("heure : %04d-%02d-%02d %02d:%02d:%02d, horloge %d, sommeil %d, batterie %d %% (%d mV, jauge %d), câble %d, charge %d\n", l.tm_year + 1900, l.tm_mon + 1, l.tm_mday, l.tm_hour, l.tm_min, l.tm_sec, horlogeOk, (int)esp_sleep_get_wakeup_cause(), (int)batt, (int)tension, (int)jauge, (int)charge, (int)enCharge);
  }
}
static void dors() {                                      // même suite que la montre Lo-Res 2.3 ; réveil par un bouton seulement
  dalle->displayOff(); while (digitalRead(BOUTON_HAUT) == LOW || digitalRead(BOUTON_BAS) == HIGH) delay(10);
  delay(30); if (pmuOk) { pmu.disableALDO2(); pmu.disableALDO3(); }
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);  // sans cela, le tactile réveillait la montre en boucle et vidait la batterie
  gpio_hold_en((gpio_num_t)TP_RESET); gpio_hold_en((gpio_num_t)AMPLI); gpio_deep_sleep_hold_en();
  esp_sleep_enable_ext0_wakeup((gpio_num_t)BOUTON_BAS, 1);
  rtc_gpio_pullup_en((gpio_num_t)BOUTON_HAUT); rtc_gpio_pulldown_dis((gpio_num_t)BOUTON_HAUT); esp_sleep_enable_ext1_wakeup(1ULL << BOUTON_HAUT, ESP_EXT1_WAKEUP_ANY_LOW);
  Serial.println("montre : sommeil profond"); Serial.flush(); esp_deep_sleep_start();
}
static void montre() {                                    // revient seulement si le bouton du haut relance l’instrument
  setCpuFrequencyMhz(80); digitalWrite(AMPLI, LOW);
  for (auto &x : {std::pair<uint8_t, uint8_t>{0x32, 0x00}, {0x17, 0x00}, {0x0E, 0xFF}, {0x12, 0x02}, {0x14, 0x00}, {0x0D, 0xFA}, {0x15, 0x00}, {0x37, 0x08}, {0x45, 0x01}}) ecrit(0x18, x.first, x.second);   // codec au repos
  ecrit(TP_ADRESSE, 0xA5, 0x03);                           // tactile en hibernation
  if (imu.begin(Wire, QMI8658_L_SLAVE_ADDRESS, I2C_SDA, I2C_SCL)) { imu.disableAccelerometer(); imu.powerDown(); }
  static Cadran c; uint32_t debut = millis(); bool bas0 = true;   // le bouton qui a réveillé la carte ne compte pas
  while (millis() - debut < 8000) {
    ordres(); batterie(30); c.batt = batt; c.charge = charge; time_t t = time(nullptr); struct tm l; localtime_r(&t, &l); c.h = l.tm_hour; c.min = l.tm_min;
    c.reglee = l.tm_year >= 126; c.date(l.tm_wday, l.tm_mday, l.tm_mon);
    envoieImage([](int y, uint8_t *q) { c.ligne(y, q); });
    if (digitalRead(BOUTON_HAUT) == LOW) return;
    bool bas = digitalRead(BOUTON_BAS) == HIGH; if (bas && !bas0) break; bas0 = bas; delay(20);
  }
  dors();
}

void setup() {
  Serial.begin(115200); Serial.setTxTimeoutMs(0); verrou = xSemaphoreCreateMutex();
  gpio_deep_sleep_hold_dis(); gpio_hold_dis((gpio_num_t)TP_RESET); gpio_hold_dis((gpio_num_t)AMPLI); rtc_gpio_deinit((gpio_num_t)BOUTON_HAUT); rtc_gpio_deinit((gpio_num_t)BOUTON_BAS);
  pinMode(BOUTON_HAUT, INPUT_PULLUP); pinMode(BOUTON_BAS, INPUT); pinMode(AMPLI, OUTPUT); digitalWrite(AMPLI, LOW); pinMode(MOTEUR_VIBREUR, OUTPUT); digitalWrite(MOTEUR_VIBREUR, LOW);
  bool su = gardeOk(), enMontre = su && garde.montre && esp_sleep_get_wakeup_cause() != ESP_SLEEP_WAKEUP_EXT1;   // le bouton du haut relance l’instrument
  auto tactile = [] { pinMode(TP_RESET, OUTPUT); digitalWrite(TP_RESET, LOW); delay(10); digitalWrite(TP_RESET, HIGH); delay(60); }; tactile();
  Wire.begin(I2C_SDA, I2C_SCL, 400000);
  pmuOk = pmu.begin(Wire, AXP2101_SLAVE_ADDRESS, I2C_SDA, I2C_SCL);
  if (pmuOk) {
    pmu.enableBattDetection(); pmu.enableBattVoltageMeasure(); pmu.enableALDO1(); pmu.enableALDO2();   // partie analogique du son, écran ; aucune tension n’est modifiée
    pmu.disableDC2(); pmu.disableDC3(); pmu.disableDC4(); pmu.disableALDO4(); pmu.disableBLDO1(); pmu.disableBLDO2(); pmu.disableDLDO1(); pmu.disableDLDO2(); pmu.disableCPUSLDO();   // reliées à rien (schéma Waveshare V1.0, relevé pour la montre Lo-Res)
  }
  for (auto &x : {std::pair<uint8_t, uint8_t>{0x47, 0xFF}, {0x48, 0xFF}, {0x49, 0xFF}, {0x4A, 0xFF}, {0x4B, 0xFF}, {0x4C, 0xFF}, {0x40, 0xC0}, {0x01, 0x7F}, {0x06, 0x07}}) ecrit(0x40, x.first, x.second);   // micros : inutilisés, éteints
  horlogeOk = horloge.begin(Wire, I2C_SDA, I2C_SCL); lisHeure(); setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); tzset();
  bool ecranOk = ecranDemarre(); if (!paquet) { Serial.println("mémoire insuffisante pour l’écran"); while (true) delay(1000); }

  if (enMontre) { montre(); setCpuFrequencyMhz(240); tactile(); }
  ecrit(TP_ADRESSE, 0xA5, 0x00);                           // tactile toujours actif : moins de délai
  imuOk = imu.begin(Wire, QMI8658_L_SLAVE_ADDRESS, I2C_SDA, I2C_SCL);
  if (imuOk) { imu.configAccelerometer(SensorQMI8658::ACC_RANGE_2G, SensorQMI8658::ACC_ODR_125Hz); imu.enableAccelerometer(); }

  synthe.demarre(); auto joue = [](const Note &n) { synthe.joue(n); };
  if (su && garde.montre) { memcpy(&moteur, garde.moteur, sizeof moteur); moteur.puits = joue; moteur.neuf = true; synthe.reprend(garde.heure); }   // reprise au même endroit
  else { moteur.puits = joue; moteur.charge(esp_random(), .15); }
  garde.montre = false; garde.version = 0;                 // un redémarrage imprévu repart d’un morceau neuf
  sonOk = sonDemarre();
  Serial.printf("Hachure 0.7 : morceau %05X, écran %d, son %d, alimentation %d, inclinaison %d, horloge %d\n", (unsigned)moteur.S.num, ecranOk, sonOk, pmuOk, imuOk, horlogeOk);
  xTaskCreatePinnedToCore(tacheSon, "son", 8192, nullptr, 20, nullptr, 0);
  xTaskCreatePinnedToCore(tacheGestes, "gestes", 6144, nullptr, 5, nullptr, 0);
}
void loop() {
  if (arret) { delay(5); return; } ordres();
  uint32_t t = millis(); dessine(); imageMs = millis() - t; static uint32_t dit = 0;
  if (t - dit > 5000) { dit = t; Serial.printf("%05X %s : image %lu ms, son %lu µs au pire sur %d, notes perdues %lu\n", (unsigned)image.m.S.num, NOM[image.m.S.vue], (unsigned long)imageMs, (unsigned long)blocPire, BLOC * 1000000 / FE, (unsigned long)synthe.perdues); blocPire = 0; }
  delay(1);
}
