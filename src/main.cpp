#include <Arduino.h>
#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();
// Halbe Bildschirmbreite (160 x 170 px) verhindert den Bus-Überlauf rechts
TFT_eSprite half = TFT_eSprite(&tft);

// Pin-Belegung der beiden Onboard-Tasten des LILYGO T-Display-S3
const int BTN_SINGLE_FEED = 0;   // BOOT-Taste: 1 Futterteilchen
const int BTN_MULTI_FEED  = 14;  // User-Taste: 3 Futterteilchen

bool lastBtn0 = HIGH;
bool lastBtn14 = HIGH;
unsigned long lastPressTime = 0;

// Zustand des Fisches
float fishX = 20.0;
float fishY = 98.0;
int dir = 1;               // 1 = rechts, -1 = links
float wigglePhase = 0.0;
float depthPhase = 0.0;
int targetFood = -1;       // Index des aktuell anvisierten Futterkorns (-1 = keins)
float eatTimer = 0.0f;     // Countdown für die Schnapp-/Kau-Animation nach dem Fressen

// Zustand der Strömung für das Seegras
float currentPhase = 0.0;

// Luftblasen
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

// Futterteilchen mit verschiedenen Formen
// type: 0 = Punkt, 1 = kleiner Kreis, 2 = größerer Kreis, 3 = kleines *
struct Food {
  float x;
  float y;
  float speed;
  uint8_t type;
  bool active;
};

const int MAX_FOOD = 16;
Food pellets[MAX_FOOD];

unsigned long lastFrame = 0;

// Erzeugt ein neues Futterteilchen mit zufälliger Form (Punkt, Kreis oder *)
void spawnFood(float x, float y) {
  for (int i = 0; i < MAX_FOOD; i++) {
    if (!pellets[i].active) {
      pellets[i].x = constrain(x, 16.0f, 304.0f);
      pellets[i].y = y;
      pellets[i].type = random(0, 4);
      pellets[i].speed = (pellets[i].type == 2) ? random(24, 31) : random(16, 24);
      pellets[i].active = true;
      return;
    }
  }
}

// Prüft die Tasten GPIO 0 und GPIO 14 auf neuen Tastendruck
void handleButtons() {
  bool btn0 = digitalRead(BTN_SINGLE_FEED);
  bool btn14 = digitalRead(BTN_MULTI_FEED);
  unsigned long now = millis();

  if (now - lastPressTime > 120) {
    if (lastBtn0 == HIGH && btn0 == LOW) {
      spawnFood(random(30, 290), 6.0);
      lastPressTime = now;
    }
    if (lastBtn14 == HIGH && btn14 == LOW) {
      float centerX = random(50, 270);
      spawnFood(centerX - 16.0, 6.0);
      spawnFood(centerX, 2.0);
      spawnFood(centerX + 16.0, 8.0);
      lastPressTime = now;
    }
  }

  lastBtn0 = btn0;
  lastBtn14 = btn14;
}

// Berechnet die individuelle Y-Höhe für jedes der 7 Zeichen (index 0..6)
int getCharY(int baseY, float phase, int index, int direction) {
  if (direction == 1) {
    float amplitude = 1.6 + (6 - index) * 0.45;
    return baseY + (int)(sin(phase + index * 0.75) * amplitude);
  } else {
    float amplitude = 1.6 + index * 0.45;
    return baseY + (int)(sin(phase - index * 0.75) * amplitude);
  }
}

// Zeichnet den ASCII-Fisch (><(((o>) inkl. offenem/geschlossenem Maul in #E25D5F
void drawWigglingFish(int x, int baseY, int direction, float phase, bool mouthOpen) {
  const char* charsRight[7] = {">", "<", "(", "(", "(", "o", mouthOpen ? "<" : ">"};
  const char* charsLeft[7]  = {mouthOpen ? ">" : "<", "o", ")", ")", ")", ">", "<"};
  const char** chars = (direction == 1) ? charsRight : charsLeft;

  int offsetRight[7] = {0, 11, 22, 30, 38, 49, 62};
  int offsetLeft[7]  = {0, 13, 24, 32, 40, 51, 62};
  int* offsets = (direction == 1) ? offsetRight : offsetLeft;

  uint16_t fishColor = half.color565(0xE2, 0x5D, 0x5F);

  half.setFreeFont(&FreeSans12pt7b);
  half.setTextColor(fishColor);
  half.setTextDatum(MC_DATUM);

  for (int i = 0; i < 7; i++) {
    int charX = x + offsets[i];
    // Bei offenem Maul 1 Pixel Abstand halten, damit die Spitze nicht das Auge 'o' berührt
    if (mouthOpen) {
      if (direction == 1 && i == 6) charX += 1;
      if (direction == -1 && i == 0) charX -= 1;
    }

    int charY = getCharY(baseY, phase, i, direction);
    half.drawString(chars[i], charX, charY);
  }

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

// Zeichnet alle aktiven Futterteilchen (Punkte, Kreise in 2 Größen und kleine *)
void drawFood(int offsetX) {
  uint16_t foodColor = half.color565(0xFF, 0xB8, 0x4D);

  for (int i = 0; i < MAX_FOOD; i++) {
    if (!pellets[i].active) continue;

    int px = (int)pellets[i].x + offsetX;
    int py = (int)pellets[i].y;

    switch (pellets[i].type) {
      case 0: // Feiner Punkt
        half.fillCircle(px, py, 1, foodColor);
        break;
      case 1: // Kleiner Kreis
        half.fillCircle(px, py, 2, foodColor);
        break;
      case 2: // Etwas größerer Kreis
        half.fillCircle(px, py, 3, foodColor);
        break;
      case 3: // Kleines Sternchen *
        half.drawLine(px - 2, py - 2, px + 2, py + 2, foodColor);
        half.drawLine(px - 2, py + 2, px + 2, py - 2, foodColor);
        half.drawLine(px, py - 3, px, py + 3, foodColor);
        break;
    }
  }
}

// Zeichnet das gesamte Aquarium um offsetX verschoben in das halbe Sprite
void drawScene(int offsetX, bool mouthOpen) {
  half.fillSprite(TFT_BLACK);

  // 1. Seegras im Hintergrund
  drawSeaweed(offsetX, currentPhase);

  // 2. Futterteilchen
  drawFood(offsetX);

  // 3. Schlängelnder Fisch
  drawWigglingFish((int)fishX + offsetX, (int)fishY, dir, wigglePhase, mouthOpen);

  // 4. Luftblasen
  for (int i = 0; i < 4; i++) {
    int wobbleX = (int)(bubbles[i].x + sin(bubbles[i].y * 0.06 + i) * 2.2);
    half.drawSmoothCircle(wobbleX + offsetX, (int)bubbles[i].y,
                          bubbles[i].radius, TFT_WHITE, 0x00FFFFFF);
  }
}

void setup() {
  pinMode(15, OUTPUT);
  digitalWrite(15, HIGH);

  pinMode(BTN_SINGLE_FEED, INPUT_PULLUP);
  pinMode(BTN_MULTI_FEED, INPUT_PULLUP);

  for (int i = 0; i < MAX_FOOD; i++) {
    pellets[i].active = false;
  }

  tft.init();
  tft.setRotation(3);

  half.createSprite(160, 170);
  lastFrame = millis();
}

void loop() {
  handleButtons();

  unsigned long now = millis();
  if (now - lastFrame < 16) return;

  float dt = (now - lastFrame) / 1000.0;
  if (dt > 0.1) dt = 0.016;
  lastFrame = now;

  // Fress-Timer herunterzählen
  if (eatTimer > 0.0f) {
    eatTimer -= dt;
    if (eatTimer < 0.0f) eatTimer = 0.0f;
  }

  // 1. Futterteilchen absinken lassen (stoppen am Boden bei Y = 162)
  for (int i = 0; i < MAX_FOOD; i++) {
    if (pellets[i].active && pellets[i].y < 162.0) {
      pellets[i].y += pellets[i].speed * dt;
      pellets[i].x += sin(pellets[i].y * 0.12 + i) * 6.0 * dt;
    }
  }

  // 2. Stabiles Ziel-Tracking über die Körpermitte des Fisches
  float fishCenterX = fishX + 31.0f;
  float mouthX = (dir == 1) ? (fishX + 62.0f) : fishX;

  if (targetFood != -1 && !pellets[targetFood].active) {
    targetFood = -1;
  }

  float currentTargetDistSq = 999999.0f;
  if (targetFood != -1) {
    float dx = pellets[targetFood].x - fishCenterX;
    float dy = pellets[targetFood].y - fishY;
    currentTargetDistSq = dx * dx + dy * dy;
  }

  for (int i = 0; i < MAX_FOOD; i++) {
    if (!pellets[i].active) continue;
    float dx = pellets[i].x - fishCenterX;
    float dy = pellets[i].y - fishY;
    float distSq = dx * dx + dy * dy;

    if (targetFood == -1 || distSq < currentTargetDistSq * 0.45f) {
      targetFood = i;
      currentTargetDistSq = distSq;
    }
  }

  // 3. Fisch bewegen: gezielt zum eingeloggten Futter oder auf Patrouille
  if (targetFood != -1) {
    float dxCenter = pellets[targetFood].x - fishCenterX;
    float dxMouth  = pellets[targetFood].x - mouthX;
    float dy       = pellets[targetFood].y - fishY;

    if (dxCenter > 10.0f)       dir = 1;
    else if (dxCenter < -10.0f) dir = -1;

    float moveSpeedX = (abs(dxMouth) < 12.0f && abs(dy) > 10.0f) ? 10.0f : 52.0f;
    fishX += dir * moveSpeedX * dt;
    fishY += constrain(dy * 3.2f, -55.0f, 55.0f) * dt;
    wigglePhase += 6.0f * dt;

    // Futter fressen und Schnapp-Animation starten
    if ((abs(dxMouth) < 12.0f || abs(dxCenter) < 13.0f) && abs(dy) < 11.0f) {
      pellets[targetFood].active = false;
      targetFood = -1;
      eatTimer = 0.35f;
    }
  } else {
    fishX += dir * 36.0f * dt;
    if (fishX > 246.0f) dir = -1;
    if (fishX < 10.0f)  dir = 1;

    depthPhase += 0.6f * dt;
    float patrolY = 98.0f + sin(depthPhase) * 42.0f;
    fishY += (patrolY - fishY) * 3.0f * dt;
    wigglePhase += 4.0f * dt;
  }

  fishX = constrain(fishX, 8.0f, 248.0f);
  fishY = constrain(fishY, 18.0f, 156.0f);
  currentPhase += 1.4f * dt;

  // 4. Maulzustand bestimmen (erst öffnen beim Annähern, dann zuschnappen & kauen)
  float updatedMouthX = (dir == 1) ? (fishX + 62.0f) : fishX;
  bool mouthOpen = false;
  if (eatTimer > 0.0f) {
    mouthOpen = ((int)(eatTimer * 14.0f) % 2 == 1);
  } else if (targetFood != -1 &&
             abs(pellets[targetFood].x - updatedMouthX) < 22.0f &&
             abs(pellets[targetFood].y - fishY) < 18.0f) {
    mouthOpen = true;
  }

  // 5. Luftblasen bis ganz über den oberen Rand aufsteigen lassen
  for (int i = 0; i < 4; i++) {
    bubbles[i].y -= bubbles[i].speed * dt;
    if (bubbles[i].y < -5) {
      bubbles[i].y = fishY - 4;
      bubbles[i].x = (dir == 1) ? (fishX + 66) : (fishX - 4);
      bubbles[i].radius = random(2, 6);
      bubbles[i].speed = 13.0 + bubbles[i].radius * 3.0;
    }
  }

  // 6. Linke und rechte Bildschirmhälfte mit identischem Maulzustand senden
  drawScene(0, mouthOpen);
  half.pushSprite(0, 0);

  drawScene(-160, mouthOpen);
  half.pushSprite(160, 0);
}