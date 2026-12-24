// Hachure – instrument génératif en noir et blanc. Ce fichier relie le moteur à la carte.
// Cœur 0 : le son, puis les doigts, les boutons et l’inclinaison. Cœur 1 : l’image.
//
// Bouton du haut : appui bref = nouveau morceau, appui long = écran suivant,
//                  tenu en glissant un doigt = volume (de bas en haut) et densité (de gauche à droite).
// Bouton du bas :  appui bref = pause ou lecture, tenu = bégayer, avec le bouton du haut = figer ou reprendre.
// En pause : toucher l’écran relance. Écran éteint après 1 minute ; sur batterie, carte éteinte après 10 minutes.
#include <Arduino.h>
#include <Wire.h>
#include <Arduino_GFX_Library.h>
#include <SensorQMI8658.hpp>
#define XPOWERS_CHIP_AXP2101
#include <XPowersLib.h>
#include <driver/i2s_std.h>
#include "broches.h"
#include "image.h"
#include "synthe.h"
extern "C" {
#include "es8311.h"
}

static Moteur moteur; static Synthe synthe; static Image image;
static SemaphoreHandle_t verrou;                       // protège moteur, synthe et le mot
struct Verrou { Verrou() { xSemaphoreTake(verrou, portMAX_DELAY); } ~Verrou() { xSemaphoreGive(verrou); } };
static char mot[32] = ""; static uint32_t motFin = 0;
static void dire(const char *t, uint32_t ms = 1400) { strlcpy(mot, t, sizeof mot); motFin = millis() + ms; }

// ---------- pause ----------
static volatile bool pause_ = false; static volatile uint32_t pauseDepuis = 0;
static void pause(bool oui) { if (oui == pause_) return; pauseDepuis = millis(); pause_ = oui; motFin = millis(); }   // le temps du moteur s’arrête avec le son : l’image se fige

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
  static float b[BLOC]; static int16_t s[BLOC * 2]; int muet = 40; size_t ecrit; float g = 1;   // g : fondu de la pause, un bloc
  auto envoie = [&] { if (!sonOk || i2s_channel_write(sortie, s, sizeof s, &ecrit, portMAX_DELAY) != ESP_OK) vTaskDelay(pdMS_TO_TICKS(3)); };   // sans codec, l’image continue
  for (;;) {
    uint32_t t0 = micros();
    if (g == 0 && (pause_ || muet)) {                       // en pause : silence, ampli coupé ; à la reprise, il s’ouvre avant la musique
      if (pause_) { digitalWrite(AMPLI, LOW); muet = 8; } else if (!--muet) digitalWrite(AMPLI, HIGH);
      memset(s, 0, sizeof s); envoie(); continue;
    }
    { Verrou v; moteur.avance(synthe.maintenant() + (double)BLOC / FE); synthe.bloc(moteur, b); }
    uint32_t d = micros() - t0; if (d > blocPire) blocPire = d;
    const float pas = pause_ ? -1.f / BLOC : g < 1 ? 1.f / BLOC : 0;
    for (int i = 0; i < BLOC; i++) { g = constrain(g + pas, 0.f, 1.f); s[2 * i] = s[2 * i + 1] = muet ? 0 : (int16_t)(b[i] * g * 32000); }
    if (muet && !--muet) digitalWrite(AMPLI, HIGH);      // l’ampli s’ouvre sur du silence
    envoie();
  }
}

// ---------- doigts : FT3168, deux au plus ----------
static bool hautTenu = false, hautServi = false;         // le bouton du haut est tenu ; il a servi à autre chose
struct Contact { bool la = false; int x, y, x0, y0; uint32_t vu = 0; double vol0, dens0; bool regle = false; Doigt d; };
static Contact contacts[2];
static void pose(Contact &c, int x, int y) {
  Verrou v; bool neuf = !c.la; if (neuf) { if (!hautTenu) pause(false); c.la = true; c.x0 = x; c.y0 = y; c.regle = hautTenu; c.vol0 = moteur.S.vol; c.dens0 = moteur.S.dens; c.d = Doigt(); } else if (x == c.x && y == c.y) return;
  c.x = x; c.y = y; char t[32] = "";
  if (c.regle) {
    int dx = x - c.x0, dy = c.y0 - y; hautServi = true; if (max(abs(dx), abs(dy)) < 12) return;
    if (abs(dy) >= abs(dx)) { moteur.S.vol = constrain(c.vol0 + dy / 400., 0., 1.); snprintf(t, sizeof t, "Volume %d %%", (int)lround(moteur.S.vol * 100)); }
    else { moteur.S.dens = constrain(c.dens0 + dx / 320., 0., 1.); snprintf(t, sizeof t, "Densit\x7f %d %%", (int)lround(moteur.S.dens * 100)); }
  } else { if (neuf) moteur.doigts++; moteur.pose(c.d, x, y, synthe.maintenant(), t, sizeof t); }
  if (t[0]) dire(t);
}
static void leve(Contact &c) { if (!c.la) return; Verrou v; if (!c.regle) { moteur.leve(c.d); moteur.doigts--; } c.la = false; }
static void doigts() {
  uint8_t r[11]; Wire.beginTransmission(TP_ADRESSE); Wire.write(0x02);
  bool ok = Wire.endTransmission(false) == 0 && Wire.requestFrom(TP_ADRESSE, 11) == 11; if (ok) for (auto &q : r) q = Wire.read();
  uint32_t t = millis(); int n = ok ? min(r[0] & 15, 2) : 0;
  // chaque point garde son numéro (4 bits hauts de Y) tant que le doigt reste posé ; deuxième point : à vérifier sur la carte
  for (int i = 0; i < n; i++) { const uint8_t *p = r + 1 + i * 6; int id = p[2] >> 4 & 1; contacts[id].vu = t; pose(contacts[id], min((p[0] & 15) << 8 | p[1], LARGEUR - 1), min((p[2] & 15) << 8 | p[3], HAUTEUR - 1)); }
  for (auto &c : contacts) if (c.la && t - c.vu > 40) leve(c);   // une lecture manquée ne coupe pas un geste
}
static void leveTout() { for (auto &c : contacts) leve(c); }

// ---------- boutons ----------
static void boutons() {
  static uint32_t hautDepuis = 0, basDepuis = 0; static bool basTenu = false, tenuAuDepart = true;
  bool haut = digitalRead(BOUTON_HAUT) == LOW, bas = digitalRead(BOUTON_BAS) == HIGH; uint32_t t = millis(); static uint32_t change = 0;
  if (tenuAuDepart) { if (haut || bas) return; tenuAuDepart = false; }        // le doigt qui vient d’allumer la carte ne compte pas
  if (t - change < 25) return;                                               // rebonds
  if (haut != hautTenu) {
    change = t; hautTenu = haut;
    if (haut) { hautDepuis = t; hautServi = false; }
    else if (!hautServi) { leveTout(); Verrou v; moteur.suivant(synthe.maintenant()); pause(false); }
  } else if (haut && !hautServi && t - hautDepuis > 600) {
    static const char *NOM[] = {"Ensemble", "Code", "Trame", "Signal"};
    hautServi = true; leveTout(); Verrou v; moteur.S.vue = (moteur.S.vue + 1) % NB_VUES; dire(NOM[moteur.S.vue]);
  }
  static bool deux = false;                                                  // les deux boutons ensemble
  if (bas != basTenu) {
    change = t; basTenu = bas;
    if (bas) { basDepuis = t; deux = hautTenu; if (deux) hautServi = true; return; }
    Verrou v;
    if (moteur.S.begaie) moteur.S.begaie = false;
    else if (deux) { moteur.S.fige = !moteur.S.fige; dire(moteur.S.fige ? "Fig\x7f" : "Reprise"); }
    else pause(!pause_);
  } else if (bas && !deux && !pause_ && !moteur.S.begaie && t - basDepuis > 220) { Verrou v; moteur.S.begaie = true; }
}

// ---------- inclinaison : écart avec la position habituelle, qui se recale lentement ----------
static SensorQMI8658 imu; static bool imuOk = false;
static void incline() {
  static uint32_t avant = 0; static float rx, ry; static int n = 0; uint32_t t = millis(); if (!imuOk || pause_ || t - avant < 20) return; avant = t;
  float ax, ay, az; if (!imu.getAccelerometer(ax, ay, az)) return;
  float x = INCLINE_X(ax, ay), y = INCLINE_Y(ax, ay); if (n < 25) { n++; rx += (x - rx) / n; ry += (y - ry) / n; return; }
  rx += (x - rx) * .001f; ry += (y - ry) * .001f;           // environ 20 secondes
  auto sec = [](float v) { v /= .57f; float a = fabsf(v) - .12f; return a <= 0 ? 0.f : copysignf(min(a / .88f, 1.f), v); };   // 35 degrés = maximum, zone morte au centre
  Verrou v; moteur.S.tx += (sec(x - rx) - moteur.S.tx) * .2; moteur.S.ty += (sec(y - ry) - moteur.S.ty) * .2;
  if (fabs(moteur.S.tx) < .002) moteur.S.tx = 0; if (fabs(moteur.S.ty) < .002) moteur.S.ty = 0;
}
static XPowersPMU pmu; static bool pmuOk = false;
static void tacheGestes(void *) {
  for (;;) {
    boutons(); doigts(); incline(); vTaskDelay(pdMS_TO_TICKS(6));
    static uint32_t vu = 0; uint32_t t = millis(); if (!pause_ || t - vu < 5000) continue; vu = t;
    if (t - pauseDepuis > 600000 && pmuOk && !pmu.isVbusIn()) pmu.shutdown();   // le bouton du bas la rallume
  }
}

// ---------- écran ----------
static Arduino_DataBus *bus; static Arduino_CO5300 *dalle;
constexpr int BANDE = 8; static uint16_t *paquet; static uint32_t empreinte[HAUTEUR / BANDE + 1]; static uint16_t GRIS[256];
static void dessine() {
  { Verrou v; image.m = moteur; if (moteur.neuf) { moteur.neuf = false; char t[8]; snprintf(t, sizeof t, "%05X", (unsigned)moteur.S.num); dire(t, 2000); } if ((int32_t)(motFin - millis()) > 0) strcpy(image.mot, mot); else strcpy(image.mot, pause_ ? "Pause" : ""); }
  image.prepare(synthe.maintenant());
  static uint8_t l[LARGEUR + 2] __attribute__((aligned(4)));
  for (int y = 0, k = 0; y < HAUTEUR; y += BANDE, k++) {     // par bandes de 8 lignes : seules celles qui ont changé partent
    int h = min(BANDE, HAUTEUR - y); uint32_t e = 2166136261u; uint16_t *p = paquet;
    for (int j = 0; j < h; j++) { image.ligne(y + j, l); for (int i = 0; i < LARGEUR; i++) *p++ = GRIS[l[i]]; const uint32_t *m = (const uint32_t *)l; for (int i = 0; i < (LARGEUR + 2) / 4; i++) e = (e ^ m[i]) * 16777619u; }
    if (e == empreinte[k]) continue; empreinte[k] = e;
    dalle->startWrite(); dalle->writeAddrWindow(0, y, LARGEUR, h); bus->writeBytes((uint8_t *)paquet, LARGEUR * h * 2); dalle->endWrite();
  }
}

void setup() {
  Serial.begin(115200); Serial.setTxTimeoutMs(0); verrou = xSemaphoreCreateMutex();
  pinMode(BOUTON_HAUT, INPUT_PULLUP); pinMode(BOUTON_BAS, INPUT);
  pinMode(TP_RESET, OUTPUT); digitalWrite(TP_RESET, LOW); delay(10); digitalWrite(TP_RESET, HIGH); delay(60);
  Wire.begin(I2C_SDA, I2C_SCL, 400000);
  pmuOk = pmu.begin(Wire, AXP2101_SLAVE_ADDRESS, I2C_SDA, I2C_SCL);
  if (pmuOk) { pmu.enableALDO1(); pmu.enableALDO2(); }        // partie analogique du son, écran ; aucune tension n’est modifiée
  Wire.beginTransmission(TP_ADRESSE); Wire.write(0xA5); Wire.write(0x00); Wire.endTransmission();   // tactile toujours actif : moins de délai
  imuOk = imu.begin(Wire, QMI8658_L_SLAVE_ADDRESS, I2C_SDA, I2C_SCL);
  if (imuOk) { imu.configAccelerometer(SensorQMI8658::ACC_RANGE_2G, SensorQMI8658::ACC_ODR_125Hz); imu.enableAccelerometer(); }

  bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3);
  dalle = new Arduino_CO5300(bus, LCD_RESET, 0, LARGEUR, HAUTEUR, LCD_COLONNE, 0, 0, 0);
  bool ecranOk = dalle->begin(); dalle->fillScreen(0); dalle->setBrightness(200);
  paquet = (uint16_t *)heap_caps_aligned_alloc(16, LARGEUR * BANDE * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  for (int i = 0; i < 256; i++) { uint16_t c = (i >> 3) << 11 | (i >> 2) << 5 | i >> 3; GRIS[i] = c >> 8 | c << 8; }
  if (!paquet) { Serial.println("mémoire insuffisante pour l’écran"); while (true) delay(1000); }

  synthe.demarre(); moteur.puits = [](const Note &n) { synthe.joue(n); }; moteur.charge(esp_random(), .15);
  sonOk = sonDemarre();
  Serial.printf("Hachure 0.2 : morceau %05X, écran %d, son %d, alimentation %d, inclinaison %d\n", (unsigned)moteur.S.num, ecranOk, sonOk, pmuOk, imuOk);
  xTaskCreatePinnedToCore(tacheSon, "son", 8192, nullptr, 20, nullptr, 0);
  xTaskCreatePinnedToCore(tacheGestes, "gestes", 6144, nullptr, 5, nullptr, 0);
}
void loop() {
  static bool eteint = false; bool dort = pause_ && millis() - pauseDepuis > 60000;
  if (dort != eteint) { eteint = dort; if (dort) dalle->displayOff(); else { memset(empreinte, 0, sizeof empreinte); dalle->displayOn(); } }
  if (eteint) { delay(20); return; }
  uint32_t t = millis(); dessine(); imageMs = millis() - t; static uint32_t dit = 0;
  if (t - dit > 5000) { dit = t; Serial.printf("%05X : image %lu ms, son %lu µs au pire sur %d, notes perdues %lu\n", (unsigned)image.m.S.num, (unsigned long)imageMs, (unsigned long)blocPire, BLOC * 1000000 / FE, (unsigned long)synthe.perdues); blocPire = 0; }
  delay(pause_ ? 15 : 1);
}
