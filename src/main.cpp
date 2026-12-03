#include <Arduino.h>
#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();
// Halbe Bildschirmbreite (160 x 170 px) verhindert den Bus-Überlauf rechts
TFT_eSprite half = TFT_eSprite(&tft);

// Zustand des Fisches
float fishX = 20.0;
int dir = 1;               // 1 = rechts, -1 = links
float wigglePhase = 0.0;   // Steuert die Schlängelbewegung der einzelnen Zeichen
float depthPhase = 0.0;    // Steuert das Auf- und Abtauchen im Becken

// Zustand der Strömung für das Seegras
float currentPhase = 0.0;

// Struktur und Array für Luftblasen (speed in Pixeln pro Sekunde)
struct Bubble {
  float x;
  float y;
  float speed;
  int radius;
};

Bubble bubbles[4] = {
  {110, 85, 19.0, 2},
  {145, 55, 25.0, 4},
  {190, 110, 22.0, 3},
  {230, 40, 28.0, 5}
};

unsigned long lastFrame = 0;

// Berechnet die individuelle Y-Höhe für jedes der 7 Zeichen (index 0..6)
int getCharY(int baseY, float phase, int index, int direction) {
  if (direction == 1) {
    // Kopf rechts (index 6), Schwanz links (index 0): Welle läuft von 6 nach 0
    float amplitude = 1.6 + (6 - index) * 0.45;
    return baseY + (int)(sin(phase + index * 0.75) * amplitude);
  } else {
    // Kopf links (index 0), Schwanz rechts (index 6): Welle läuft von 0 nach 6
    float amplitude = 1.6 + index * 0.45;
    return baseY + (int)(sin(phase - index * 0.75) * amplitude);
  }
}

// Zeichnet den proportionierten ASCII-Fisch (><(((o>) mit größerem Auge (75 px breit)
void drawWigglingFish(int x, int baseY, int direction, float phase) {
  // Zeichenfolge je nach Schwimmrichtung
  const char* charsRight[7] = {">", "<", "(", "(", "(", "o", ">"};
  const char* charsLeft[7]  = {"<", "o", ")", ")", ")", ">", "<"};
  const char** chars = (direction == 1) ? charsRight : charsLeft;

  // Abstände der einzelnen Zeichen in Pixeln (für o und > etwas mehr Platz)
  int offsetRight[7] = {0, 11, 22, 30, 38, 49, 62};
  int offsetLeft[7]  = {0, 13, 24, 32, 40, 51, 62};
  int* offsets = (direction == 1) ? offsetRight : offsetLeft;

  uint16_t fishColor = half.color565(0xE2, 0x5D, 0x5F);

  half.setFreeFont(&FreeSans12pt7b); // Alternativ: &FreeMono12pt7b
  half.setTextColor(fishColor);       // Ohne 2. Farbe = transparenter Hintergrund!
  half.setTextDatum(MC_DATUM);       // Zeichen mittig auf (x, y[i]) zentrieren

  for (int i = 0; i < 7; i++) {
    int charY = getCharY(baseY, phase, i, direction);
    half.drawString(chars[i], x + offsets[i], charY);
  }

  // Ausrichtung für die restliche Szene (Wellen) zurücksetzen
  half.setTextDatum(TL_DATUM);
}

// Zeichnet organisch wiegendes Seegras am Boden
void drawSeaweed(int offsetX, float phase) {
  int baseX[] = {24, 72, 130, 188, 245, 294};
  int segments[] = {4, 3, 5, 4, 3, 5};

  for (int i = 0; i < 6; i++) {
    float prevX = baseX[i];
    float prevY = 167;
    float stalkPhase = phase - baseX[i] * 0.022;

    for (int s = 1; s <= segments[i]; s++) {
      float wave = sin(stalkPhase - s * 0.55) * 0.7 + sin(stalkPhase * 0.43 - s * 0.3) * 0.3;
      float bend = wave * (s * 2.3);

      float nextX = baseX[i] + bend;
      float nextY = prevY - 10;

      half.drawWideLine((int)prevX + offsetX, (int)prevY,
                        (int)nextX + offsetX, (int)nextY,
                        2.2, TFT_GREEN, 0x00FFFFFF);
      prevX = nextX;
      prevY = nextY;
    }
  }
}

// Zeichnet das gesamte Aquarium um offsetX verschoben in das halbe Sprite
void drawScene(int offsetX, int currentFishY) {
  half.fillSprite(TFT_BLACK);
  half.setTextDatum(TL_DATUM);

  // 1. Wasseroberfläche über die gesamten 320 Pixel
  half.setTextFont(4);
  half.setTextColor(TFT_BLUE, TFT_BLACK);
  for (int wx = 6; wx < 314; wx += 22) {
    half.drawString("~", wx + offsetX, 2);
  }

  // 2. Seegras zuerst zeichnen, damit der Fisch davor hindurchschwimmen kann
  drawSeaweed(offsetX, currentPhase);

  // 3. Schlängelnder Fisch
  drawWigglingFish((int)fishX + offsetX, currentFishY, dir, wigglePhase);

  // 4. Langsam aufsteigende kreisförmige Luftblasen
  for (int i = 0; i < 4; i++) {
    int wobbleX = (int)(bubbles[i].x + sin(bubbles[i].y * 0.06 + i) * 2.2);
    half.drawSmoothCircle(wobbleX + offsetX, (int)bubbles[i].y,
                          bubbles[i].radius, TFT_WHITE, 0x00FFFFFF);
  }
}

void setup() {
  pinMode(15, OUTPUT);
  digitalWrite(15, HIGH);

  tft.init();
  tft.setRotation(3);

  half.createSprite(160, 170);
  lastFrame = millis();
}

void loop() {
  unsigned long now = millis();
  if (now - lastFrame < 16) return;

  float dt = (now - lastFrame) / 1000.0;
  if (dt > 0.1) dt = 0.016;
  lastFrame = now;

  // 1. Fisch mit 36 Pixeln pro Sekunde bewegen (Breite = 75 px -> dreht bei 235 um)
  fishX += dir * 36.0 * dt;
  if (fishX > 235.0) dir = -1;
  if (fishX < 10.0)  dir = 1;

  // 2. Phasen zeitabhängig weiterschalten
  wigglePhase += 4.0 * dt;
  depthPhase += 0.6 * dt;
  currentPhase += 1.4 * dt;

  int currentFishY = 98 + (int)(sin(depthPhase) * 42);

  // 3. Luftblasen zeitabhängig aufsteigen lassen
  for (int i = 0; i < 4; i++) {
    bubbles[i].y -= bubbles[i].speed * dt;
    if (bubbles[i].y < 28) {
      bubbles[i].y = currentFishY - 4;
      bubbles[i].x = (dir == 1) ? ((int)fishX + 77) : ((int)fishX - 4);
      bubbles[i].radius = random(2, 6);
      bubbles[i].speed = 13.0 + bubbles[i].radius * 3.0;
    }
  }

  // 4. Linke und rechte Bildschirmhälfte getrennt senden
  drawScene(0, currentFishY);
  half.pushSprite(0, 0);

  drawScene(-160, currentFishY);
  half.pushSprite(160, 0);
}