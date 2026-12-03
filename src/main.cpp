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

// Struktur und Array für Luftblasen (speed ist jetzt in Pixeln pro Sekunde angegeben)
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

// Zeichnet den proportionierten ASCII-Fisch (><(((o>) mit Schlängelbewegung (72 px breit)
void drawWigglingFish(int x, int baseY, int direction, float phase) {
  uint32_t color = TFT_CYAN;
  uint32_t transparentBg = 0x00FFFFFF;
  float stroke = 1.7;

  int y[7];
  for (int i = 0; i < 7; i++) {
    y[i] = getCharY(baseY, phase, i, direction);
  }

  if (direction == 1) {
    // Schwimmt nach rechts: > < ( ( ( o >
    half.drawWideLine(x + 2, y[0] - 5, x + 9, y[0], stroke, color, transparentBg);
    half.drawWideLine(x + 2, y[0] + 5, x + 9, y[0], stroke, color, transparentBg);

    half.drawWideLine(x + 18, y[1] - 5, x + 11, y[1], stroke, color, transparentBg);
    half.drawWideLine(x + 18, y[1] + 5, x + 11, y[1], stroke, color, transparentBg);

    half.drawSmoothArc(x + 34, y[2], 12, 11, 30, 150, color, transparentBg, true);
    half.drawSmoothArc(x + 43, y[3], 12, 11, 30, 150, color, transparentBg, true);
    half.drawSmoothArc(x + 52, y[4], 12, 11, 30, 150, color, transparentBg, true);

    half.drawSmoothCircle(x + 54, y[5], 4, color, transparentBg);

    half.drawWideLine(x + 63, y[6] - 5, x + 71, y[6], stroke, color, transparentBg);
    half.drawWideLine(x + 63, y[6] + 5, x + 71, y[6], stroke, color, transparentBg);
  } else {
    // Schwimmt nach links: < o ) ) ) > <
    half.drawWideLine(x + 9, y[0] - 5, x + 1, y[0], stroke, color, transparentBg);
    half.drawWideLine(x + 9, y[0] + 5, x + 1, y[0], stroke, color, transparentBg);

    half.drawSmoothCircle(x + 18, y[1], 4, color, transparentBg);

    half.drawSmoothArc(x + 20, y[2], 12, 11, 210, 330, color, transparentBg, true);
    half.drawSmoothArc(x + 29, y[3], 12, 11, 210, 330, color, transparentBg, true);
    half.drawSmoothArc(x + 38, y[4], 12, 11, 210, 330, color, transparentBg, true);

    half.drawWideLine(x + 54, y[5] - 5, x + 61, y[5], stroke, color, transparentBg);
    half.drawWideLine(x + 54, y[5] + 5, x + 61, y[5], stroke, color, transparentBg);

    half.drawWideLine(x + 70, y[6] - 5, x + 63, y[6], stroke, color, transparentBg);
    half.drawWideLine(x + 70, y[6] + 5, x + 63, y[6], stroke, color, transparentBg);
  }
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
  lastFrame = millis(); // Startzeitpunkt sauber setzen, damit Bild 1 nicht springt
}

void loop() {
  unsigned long now = millis();
  // 16 ms pro Bild entspricht ca. 60 FPS
  if (now - lastFrame < 16) return;

  // Vergangene Zeit seit dem letzten Bild in Sekunden (Delta-Time)
  float dt = (now - lastFrame) / 1000.0;
  if (dt > 0.1) dt = 0.016; // Sicherheitsgrenze gegen große Sprünge
  lastFrame = now;

  // 1. Fisch mit 36 Pixeln pro Sekunde bewegen
  fishX += dir * 36.0 * dt;
  if (fishX > 238.0) dir = -1;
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
      bubbles[i].x = (dir == 1) ? ((int)fishX + 74) : ((int)fishX - 4);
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