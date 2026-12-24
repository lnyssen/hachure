// Carte Waveshare ESP32-S3-Touch-AMOLED-2.06. Broches : https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.06
#pragma once
#define LCD_SDIO0 4
#define LCD_SDIO1 5
#define LCD_SDIO2 6
#define LCD_SDIO3 7
#define LCD_SCLK 11
#define LCD_CS 12
#define LCD_RESET 8
#define LCD_COLONNE 22       // la dalle commence à la colonne 22
#define I2C_SDA 15           // tactile, centrale inertielle, alimentation et codec
#define I2C_SCL 14
#define TP_INT 38
#define TP_RESET 9
#define TP_ADRESSE 0x38      // FT3168
#define BOUTON_HAUT 0        // BOOT, bas = appuyé
#define BOUTON_BAS 10        // PWR, haut = appuyé ; tenu 6 s, il coupe la carte
#define I2S_MCLK 16
#define I2S_BCLK 41
#define I2S_LRCK 45
#define I2S_DOUT 40
#define AMPLI 46
#define MOTEUR_VIBREUR 18
// À vérifier sur la carte : le sens de l’inclinaison à l’écran.
#define INCLINE_X(ax, ay) (ax)
#define INCLINE_Y(ax, ay) (ay)
