/*
  Teno WiFi Revealer 2026 - Port para LilyGo T-Embed CC1101
  ============================================================
  Basado en: https://github.com/TenoTrash/CardputerWiFiRevealer

  Controles:
  - Girar encoder: scroll arriba/abajo
  - Click encoder (GPIO 0): ver contraseña / volver
  - Botón usuario (GPIO 6): mantener 2s → reboot al Launcher
*/

#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <WiFi.h>
#include <SD.h>
#include <esp_sleep.h>
#include <vector>

// ──────────── PINES ────────────
#define DISPLAY_BL      21
#define SD_CS           13
#define ENCODER_A        4
#define ENCODER_B        5
#define ENCODER_BTN      0
#define BTN_USER         6

// ──────────── COLORES ────────────
#define COLOR_BG        TFT_BLACK
#define COLOR_TITLE     TFT_GREENYELLOW
#define COLOR_NORMAL    TFT_WHITE
#define COLOR_FOUND     TFT_GREEN
#define COLOR_DETAIL    TFT_YELLOW
#define COLOR_SCROLL    TFT_DARKGREY
#define COLOR_MATRIX1   0x07E0
#define COLOR_MATRIX2   0x0560

// ──────────── CONFIG ────────────
const int W              = 320;
const int H              = 170;
const int HEADER_H       = 20;
const int FOOTER_H       = 13;
const int LINE_H         = 19;
const int LINES_PER_PAGE = 6;
const int SSID_MAX_CHARS = 32;
const int SSID_SCROLL_DELAY = 280;

// ──────────── STRUCT ────────────
struct WifiNet {
  String ssid;
  int    rssi;
  bool   cracked;
  String password;
};

// ──────────── GLOBALES ────────────
TFT_eSPI tft = TFT_eSPI();
std::vector<WifiNet> nets;

int  scrollOffset  = 0;
int  selectedIdx   = 0;
bool showingPass   = false;
bool sdOk          = false;

int           ssidScrollPos  = 0;
unsigned long lastSsidScroll = 0;

volatile int  encoderPos     = 0;
int           lastEncoderPos = 0;

// ──────────── ISR ENCODER ────────────
void IRAM_ATTR encoderISR() {
  static uint8_t lastState = 0;
  uint8_t a = digitalRead(ENCODER_A);
  uint8_t b = digitalRead(ENCODER_B);
  uint8_t state = (a << 1) | b;
  if (state != lastState) {
    if ((lastState == 0b10 && state == 0b00) ||
        (lastState == 0b01 && state == 0b11)) encoderPos++;
    else if ((lastState == 0b00 && state == 0b10) ||
             (lastState == 0b11 && state == 0b01)) encoderPos--;
    lastState = state;
  }
}

// ──────────── REBOOT AL LAUNCHER ────────────
void rebootToLauncher() {
  tft.fillScreen(COLOR_BG);
  tft.setTextColor(COLOR_TITLE, COLOR_BG);
  tft.setTextSize(2);
  tft.setCursor(20, H / 2 - 28);
  tft.print("Volviendo al");
  tft.setCursor(20, H / 2 - 4);
  tft.print("Launcher...");
  tft.setTextSize(1);
  tft.setTextColor(COLOR_SCROLL, COLOR_BG);
  tft.setCursor(20, H / 2 + 22);
  tft.print("Al ver la pantalla del Launcher, presiona el encoder");
  delay(2500);
  digitalWrite(DISPLAY_BL, LOW);

  esp_sleep_enable_timer_wakeup(1);
  esp_deep_sleep_start();
}

// ──────────── SPLASH MATRIX ────────────
void drawSplash() {
  const int COLS = W / 8;
  const int ROWS = H / 10;
  const char* chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!@#$%";
  int charCount = strlen(chars);

  int colPos[41]   = {0};
  int colSpeed[41] = {0};
  bool colActive[41] = {false};

  for (int i = 0; i < COLS; i++) {
    colPos[i]    = random(-ROWS, 0);
    colSpeed[i]  = random(1, 4);
    colActive[i] = random(2);
  }

  tft.fillScreen(COLOR_BG);

  unsigned long start = millis();
  while (millis() - start < 2800) {
    for (int col = 0; col < COLS; col++) {
      if (!colActive[col]) continue;
      int x = col * 8;
      int y = colPos[col] * 10;

      if (y >= 0 && y < H) {
        tft.setTextSize(1);
        tft.setTextColor(TFT_WHITE, COLOR_BG);
        tft.setCursor(x, y);
        tft.print(chars[random(charCount)]);
      }
      if (y - 10 >= 0 && y - 10 < H) {
        tft.setTextColor(COLOR_MATRIX1, COLOR_BG);
        tft.setCursor(x, y - 10);
        tft.print(chars[random(charCount)]);
      }
      for (int k = 2; k < 6; k++) {
        int ty = y - k * 10;
        if (ty >= 0 && ty < H) {
          tft.setTextColor(COLOR_MATRIX2, COLOR_BG);
          tft.setCursor(x, ty);
          tft.print(chars[random(charCount)]);
        }
      }
      int clearY = y - 70;
      if (clearY >= 0 && clearY < H)
        tft.fillRect(x, clearY, 8, 10, COLOR_BG);

      colPos[col] += colSpeed[col];
      if (colPos[col] > ROWS + 8) {
        colPos[col]    = random(-ROWS / 2, 0);
        colActive[col] = random(4) > 0;
      }
    }
    delay(40);
  }

  tft.fillScreen(COLOR_BG);
  delay(120);

  // Título
  tft.setTextSize(3);
  tft.setTextColor(COLOR_MATRIX1, COLOR_BG);
  tft.setCursor(14, H / 2 - 32);
  tft.print("WiFi-Revealer");
  tft.setTextSize(2);
  tft.setTextColor(TFT_WHITE, COLOR_BG);
  tft.setCursor(80, H / 2 + 4);
  tft.print("by  Teno");
  tft.setTextSize(1);
  tft.setTextColor(COLOR_MATRIX2, COLOR_BG);
  tft.setCursor(110, H / 2 + 30);
  tft.print("T-Embed CC1101");

  delay(1800);
}

// ──────────── BARRA DE PROGRESO ────────────
void drawScanProgress(int current, int total) {
  static const char* spinner[] = { "|", "/", "-", "\\" };
  static int spinIdx = 0;
  int barW = W - 20;
  int barX = 10;
  int barY = H / 2 + 10;
  int barH = 10;

  tft.drawRect(barX, barY, barW, barH, TFT_WHITE);
  if (total > 0) {
    int fill = (barW - 2) * current / total;
    tft.fillRect(barX + 1, barY + 1, fill, barH - 2, TFT_CYAN);
  } else {
    static int pulse = 0;
    int fill = (barW - 2) * (pulse % 100) / 100;
    tft.fillRect(barX + 1, barY + 1, barW - 2, barH - 2, COLOR_BG);
    tft.fillRect(barX + 1, barY + 1, fill, barH - 2, TFT_CYAN);
    pulse += 7;
  }
  tft.fillRect(0, barY + barH + 4, W, LINE_H, COLOR_BG);
  tft.setTextColor(COLOR_TITLE, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(barX, barY + barH + 6);
  if (total > 0)
    tft.printf("%s Verificando %d/%d...", spinner[spinIdx], current, total);
  else
    tft.printf("%s Escaneando...", spinner[spinIdx]);
  spinIdx = (spinIdx + 1) % 4;
}

// ──────────── PANTALLA DE ESCANEO ────────────
void drawScanScreen() {
  tft.fillScreen(COLOR_BG);

  tft.setTextSize(2);
  tft.setTextColor(COLOR_TITLE, COLOR_BG);
  tft.setCursor(10, H / 2 - 32);
  tft.print("WiFi-Revealer");

  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, COLOR_BG);
  tft.setCursor(204, H / 2 - 26);
  tft.print("by Teno");
}

// ──────────── POTFILE ────────────
bool lookupPotfile(const String& ssid, String& outPass) {
  if (!sdOk) return false;
  File f = SD.open("/wpa-sec.founds.potfile", FILE_READ);
  if (!f) return false;
  while (f.available()) {
    String line = f.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) continue;
    int p0 = line.indexOf(':'); if (p0 < 0) continue;
    int p1 = line.indexOf(':', p0 + 1); if (p1 < 0) continue;
    int p2 = line.indexOf(':', p1 + 1); if (p2 < 0) continue;
    String fileSsid = line.substring(p1 + 1, p2);
    String filePass = line.substring(p2 + 1);
    filePass.trim();
    if (fileSsid == ssid) { outPass = filePass; f.close(); return true; }
  }
  f.close();
  return false;
}

// ──────────── ESCANEO ────────────
void doScan() {
  nets.clear();
  scrollOffset = 0;
  selectedIdx  = 0;
  showingPass  = false;

  drawScanScreen();
  if (!sdOk) {
    tft.setTextColor(TFT_ORANGE, COLOR_BG);
    tft.setTextSize(1);
    tft.setCursor(10, H / 2 - 10);
    tft.print("(sin SD - solo scan)");
  }

  WiFi.scanNetworks(true);
  int n = -1;
  while (n < 0) { drawScanProgress(0, 0); delay(200); n = WiFi.scanComplete(); }

  // Segunda fase: verificar potfile
  drawScanScreen();

  for (int i = 0; i < n; i++) {
    drawScanProgress(i + 1, n);
    delay(50);
    WifiNet w;
    w.ssid    = WiFi.SSID(i);
    w.rssi    = WiFi.RSSI(i);
    w.cracked = lookupPotfile(w.ssid, w.password);
    nets.push_back(w);
  }
  WiFi.scanDelete();
  // Limpiar bien antes de dibujar la lista
  delay(80);
  tft.fillScreen(COLOR_BG);
}

// ──────────── DIBUJAR FILA ────────────
void drawRow(int idx, int y, bool selected) {
  tft.fillRect(0, y, W - 4, LINE_H, selected ? TFT_DARKGREY : COLOR_BG);
  WifiNet& net = nets[idx];
  uint16_t col = net.cracked ? COLOR_FOUND : COLOR_NORMAL;
  tft.setTextColor(col, selected ? TFT_DARKGREY : COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(2, y + 4);

  if (selected && (int)net.ssid.length() > SSID_MAX_CHARS) {
    String padded = net.ssid + "   ";
    int len = padded.length();
    String visible = "";
    for (int c = 0; c < SSID_MAX_CHARS; c++)
      visible += padded[(ssidScrollPos + c) % len];
    tft.printf("%-32s%4d", visible.c_str(), net.rssi);
  } else {
    String ssidShort = net.ssid;
    if ((int)ssidShort.length() > SSID_MAX_CHARS)
      ssidShort = ssidShort.substring(0, SSID_MAX_CHARS + 1) + "~";
    tft.printf("%-32s%4d", ssidShort.c_str(), net.rssi);
  }
  if (net.cracked)
    tft.fillCircle(W - 6, y + LINE_H / 2, 3, TFT_GREEN);
}

// ──────────── DIBUJAR LISTA ────────────
void drawList() {
  ssidScrollPos  = 0;
  lastSsidScroll = millis();
  tft.fillScreen(COLOR_BG);

  // ── Header ──
  tft.setTextSize(1);
  tft.setTextColor(COLOR_TITLE, COLOR_BG);
  tft.setCursor(2, 4);
  int cracked = 0;
  for (auto& n : nets) if (n.cracked) cracked++;
  tft.printf("WiFi-Revealer [%d]", (int)nets.size());
  if (cracked > 0) {
    tft.setTextColor(COLOR_FOUND, COLOR_BG);
    tft.printf("  %d crackeadas!", cracked);
  }
  if (!sdOk) {
    tft.setTextColor(TFT_ORANGE, COLOR_BG);
    tft.print(" noSD");
  }
  tft.drawFastHLine(0, HEADER_H, W, TFT_DARKGREY);

  // ── Filas ──
  int listTop = HEADER_H + 2;
  int listBot = H - FOOTER_H - 2;   // píxel justo antes del separador
  int y = listTop;
  for (int i = 0; i < LINES_PER_PAGE; i++) {
    int idx = scrollOffset + i;
    if (idx >= (int)nets.size()) break;
    // Seguridad: no dibujar si la fila se pasa del área disponible
    if (y + LINE_H > listBot) break;
    drawRow(idx, y, idx == selectedIdx);
    y += LINE_H + 1;
  }

  // ── Scrollbar ──
  if ((int)nets.size() > LINES_PER_PAGE) {
    int totalH = listBot - listTop;
    int trkH   = max(4, totalH * LINES_PER_PAGE / (int)nets.size());
    int trkY   = listTop + totalH * scrollOffset / (int)nets.size();
    tft.drawFastVLine(W - 3, listTop, totalH, COLOR_SCROLL);
    tft.drawFastVLine(W - 3, trkY, trkH, TFT_CYAN);
  }

  // ── Footer ──
  tft.drawFastHLine(0, H - FOOTER_H - 1, W, TFT_DARKGREY);
  tft.setTextColor(COLOR_SCROLL, COLOR_BG);
  tft.setCursor(2, H - FOOTER_H + 1);
  tft.print("Enc:scroll  EncBtn:pass  UsrBtn 2s:Launcher");
}

// ──────────── DIBUJAR CONTRASEÑA ────────────
void drawPassword() {
  if (selectedIdx < 0 || selectedIdx >= (int)nets.size()) return;
  WifiNet& net = nets[selectedIdx];

  tft.fillScreen(COLOR_BG);
  tft.setTextSize(1);
  tft.setTextColor(COLOR_TITLE, COLOR_BG);
  tft.setCursor(2, 4);
  tft.print("Credenciales:");
  tft.drawFastHLine(0, 16, W, TFT_DARKGREY);

  tft.setTextColor(TFT_CYAN, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(4, 22);
  tft.print("SSID:");

  tft.setTextColor(COLOR_NORMAL, COLOR_BG);
  tft.setTextSize(2);
  tft.setCursor(4, 32);
  String ssid = net.ssid;
  if ((int)ssid.length() > 26) ssid = ssid.substring(0, 25) + "~";
  tft.print(ssid);

  tft.setTextSize(1);
  tft.setTextColor(COLOR_SCROLL, COLOR_BG);
  tft.setCursor(4, 52);
  tft.printf("RSSI: %d dBm", net.rssi);

  tft.drawFastHLine(0, 64, W, TFT_DARKGREY);

  if (net.cracked) {
    tft.setCursor(4, 72);
    tft.setTextColor(TFT_CYAN, COLOR_BG);
    tft.setTextSize(1);
    tft.print("PASS:");

    tft.setTextColor(COLOR_DETAIL, COLOR_BG);
    tft.setTextSize(2);
    tft.setCursor(4, 82);
    String pass = net.password;
    if ((int)pass.length() > 26) {
      tft.print(pass.substring(0, 26));
      tft.setTextSize(1);
      tft.setCursor(4, 100);
      tft.setTextColor(COLOR_DETAIL, COLOR_BG);
      tft.print(pass.substring(26));
    } else {
      tft.print(pass);
    }
  } else {
    tft.setCursor(4, 72);
    tft.setTextSize(1);
    tft.setTextColor(COLOR_SCROLL, COLOR_BG);
    tft.print("Sin coincidencia en potfile.");
  }

  tft.drawFastHLine(0, H - FOOTER_H - 5, W, TFT_DARKGREY);
  tft.setTextColor(COLOR_SCROLL, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(2, H - FOOTER_H - 3);
  tft.print("EncBtn: volver");
}

// ──────────── SETUP ────────────
void setup() {
  Serial.begin(115200);

  pinMode(ENCODER_A,   INPUT_PULLUP);
  pinMode(ENCODER_B,   INPUT_PULLUP);
  pinMode(ENCODER_BTN, INPUT_PULLUP);
  pinMode(BTN_USER,    INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ENCODER_A), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENCODER_B), encoderISR, CHANGE);

  pinMode(DISPLAY_BL, OUTPUT);
  digitalWrite(DISPLAY_BL, HIGH);

  SPI.begin(11, 10, 9, SD_CS);

  tft.init();
  tft.setRotation(3);   // landscape 180°
  tft.fillScreen(COLOR_BG);
  tft.setTextWrap(false);

  if (SD.begin(SD_CS, SPI, 4000000)) {
    sdOk = true;
    Serial.println("SD OK");
  } else {
    Serial.println("SD no encontrada");
  }

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);

  drawSplash();
  doScan();
  drawList();
}

// ──────────── LOOP ────────────
void loop() {
  // Scroll automático SSID
  if (!showingPass && !nets.empty()) {
    WifiNet& selNet = nets[selectedIdx];
    if ((int)selNet.ssid.length() > SSID_MAX_CHARS) {
      unsigned long now = millis();
      if (now - lastSsidScroll >= SSID_SCROLL_DELAY) {
        lastSsidScroll = now;
        String padded = selNet.ssid + "   ";
        ssidScrollPos = (ssidScrollPos + 1) % padded.length();
        int rowY = (HEADER_H + 2) + (selectedIdx - scrollOffset) * (LINE_H + 1);
        drawRow(selectedIdx, rowY, true);
      }
    }
  }

  // Encoder — redibuja solo las 2 filas afectadas para minimizar flickering
  int curPos = encoderPos;
  if (curPos != lastEncoderPos) {
    int delta = curPos - lastEncoderPos;
    lastEncoderPos = curPos;
    if (!showingPass && !nets.empty()) {
      int prevIdx = selectedIdx;
      bool needFullRedraw = false;

      if (delta > 0 && selectedIdx < (int)nets.size() - 1) {
        selectedIdx++;
        if (selectedIdx >= scrollOffset + LINES_PER_PAGE) {
          scrollOffset = selectedIdx - LINES_PER_PAGE + 1;
          needFullRedraw = true;
        }
      } else if (delta < 0 && selectedIdx > 0) {
        selectedIdx--;
        if (selectedIdx < scrollOffset) {
          scrollOffset = selectedIdx;
          needFullRedraw = true;
        }
      }

      if (needFullRedraw) {
        drawList();
      } else if (selectedIdx != prevIdx) {
        // Solo redibujar la fila anterior y la nueva
        ssidScrollPos  = 0;
        lastSsidScroll = millis();
        int listTop = HEADER_H + 2;
        int prevY = listTop + (prevIdx    - scrollOffset) * (LINE_H + 1);
        int selY  = listTop + (selectedIdx - scrollOffset) * (LINE_H + 1);
        drawRow(prevIdx,    prevY, false);
        drawRow(selectedIdx, selY, true);
      }
    }
  }

  // Click encoder
  static bool lastBtnState = HIGH;
  bool btnState = digitalRead(ENCODER_BTN);
  if (btnState == LOW && lastBtnState == HIGH) {
    delay(30);
    if (digitalRead(ENCODER_BTN) == LOW) {
      if (showingPass) { showingPass = false; drawList(); }
      else if (!nets.empty()) { showingPass = true; drawPassword(); }
    }
  }
  lastBtnState = btnState;

  // Botón usuario: mantener 2s → Launcher
  static bool lastUserBtn      = HIGH;
  static unsigned long btnDown = 0;
  bool userBtn = digitalRead(BTN_USER);

  if (userBtn == LOW && lastUserBtn == HIGH)
    btnDown = millis();

  if (userBtn == LOW && lastUserBtn == LOW)
    if (millis() - btnDown > 2000)
      rebootToLauncher();

  lastUserBtn = userBtn;

  delay(10);
}
