// ================================================================
//  User_Setup.h — TFT_eSPI para LilyGo T-Embed CC1101
//  COLOCAR EN: .pio/libdeps/t_embed_cc1101/TFT_eSPI/User_Setup.h
//  (reemplazar el archivo existente después del primer build)
// ================================================================

// ── Driver ───────────────────────────────────────────────────────
#define ST7789_DRIVER       // Pantalla 1.9" IPS del T-Embed

// ── Resolución ───────────────────────────────────────────────────
#define TFT_WIDTH   170
#define TFT_HEIGHT  320

// ── Pines SPI del display ────────────────────────────────────────
#define TFT_MOSI    9
#define TFT_SCLK   11
#define TFT_CS     41
#define TFT_DC     16
#define TFT_RST    40
#define TFT_MISO   -1   // no se usa (solo escritura)

// ── Backlight ────────────────────────────────────────────────────
// Lo controlamos manualmente con digitalWrite(21, HIGH) en el código
// #define TFT_BL   21
// #define TFT_BACKLIGHT_ON HIGH

// ── Bus SPI (necesario en ESP32-S3) ──────────────────────────────
#define TFT_SPI_PORT 1      // SPI1 = HSPI en el S3

// ── Velocidad SPI ────────────────────────────────────────────────
#define SPI_FREQUENCY       40000000
#define SPI_READ_FREQUENCY  20000000

// ── Fuente incluida ──────────────────────────────────────────────
#define LOAD_GLCD    // Font 1. Original Adafruit 8 pixel font
#define LOAD_FONT2   // Font 2. Small 16 pixel high font
#define SMOOTH_FONT
