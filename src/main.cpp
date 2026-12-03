#include <Arduino.h>
#include <TFT_eSPI.h>
#include "Fish.h"
#include "Seaweed.h"

TFT_eSPI tft = TFT_eSPI();
// Halbe Bildschirmbreite (160 x 170 px) verhindert den Bus-Überlauf rechts
TFT_eSprite half = TFT_eSprite(&tft);

// Pin-Belegung der beiden Onboard-Tasten des LILYGO T-Display-S3
const int BTN_SINGLE_FEED = 0;   // BOOT-Taste: 1 Futterteilchen
const int BTN_MULTI_FEED  = 14;  // User-Taste: 3 Futterteilchen

bool lastBtn0 = HIGH;
bool lastBtn14 = HIGH;
unsigned long lastPressTime = 0;

// Instanzen unserer Klassen
Seaweed seaweed;
Fish redFish(20.0f, 98.0f, 36.0f, 0xE2EB); // Korallenrot (#E25D5F in RGB565)
Fish blueFish(200.0f, 65.0f, 29.0f, 0x4E78); // Cyan Fisch

// Luftblasen
struct Bubble {
  float x;
  float y;
  float speed;
  int radius;
};

Bubble bubbles[4] = {
  {110, 85, 19.0f, 2},
  {145, 55, 25.0f, 4},
  {190, 110, 22.0f, 3},
  {230, 40, 28.0f, 5}
};

// Futter-Vorrat
const int MAX_FOOD = 16;
Food pellets[MAX_FOOD];

unsigned long lastFrame = 0;

// Erzeugt ein neues Futterteilchen mit zufälligem ASCII-Zeichen
void spawnFood(float x, float y) {
  for (int i = 0; i < MAX_FOOD; i++) {
    if (!pellets[i].active) {
      pellets[i].x = constrain(x, 16.0f, 304.0f);
      pellets[i].y = y;
      pellets[i].type = random(0, 4);
      pellets[i].speed = (pellets[i].type == 1) ? random(24, 31) : random(16, 24);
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
      spawnFood(random(30, 290), 6.0f);
      lastPressTime = now;
    }
    if (lastBtn14 == HIGH && btn14 == LOW) {
      float centerX = random(50, 270);
      spawnFood(centerX - 16.0f, 6.0f);
      spawnFood(centerX, 2.0f);
      spawnFood(centerX + 16.0f, 8.0f);
      lastPressTime = now;
    }
  }

  lastBtn0 = btn0;
  lastBtn14 = btn14;
}

// Zeichnet alle aktiven Futterteilchen als ASCII-Zeichen ('.', 'o', '*', '+')
void drawFood(int offsetX) {
  uint16_t foodColor = half.color565(0xFF, 0xB8, 0x4D);
  const char* foodChars[4] = {".", "o", "*", "+"};

  half.setFreeFont(&FreeSans9pt7b);
  half.setTextColor(foodColor);
  half.setTextDatum(MC_DATUM);

  for (int i = 0; i < MAX_FOOD; i++) {
    if (!pellets[i].active) continue;

    int px = (int)pellets[i].x + offsetX;
    int py = (int)pellets[i].y;

    half.drawString(foodChars[pellets[i].type % 4], px, py);
  }

  half.setTextDatum(TL_DATUM);
}

// Zeichnet das gesamte Aquarium um offsetX verschoben in das halbe Sprite
void drawScene(int offsetX) {
  half.fillSprite(TFT_BLACK);

  // 1. Seegras im Hintergrund
  seaweed.draw(half, offsetX);

  // 2. ASCII-Futterteilchen
  drawFood(offsetX);

  // 3. Schlängelnder Fisch
  redFish.draw(half, offsetX);
  blueFish.draw(half, offsetX);

  // 4. Luftblasen in leichtem Cyan / Hellblau
  uint16_t bubbleColor = half.color565(0x8C, 0xEC, 0xFF);
  for (int i = 0; i < 4; i++) {
    int wobbleX = (int)(bubbles[i].x + sin(bubbles[i].y * 0.06f + i) * 2.2f);
    half.drawSmoothCircle(wobbleX + offsetX, (int)bubbles[i].y,
                          bubbles[i].radius, bubbleColor, 0x00FFFFFF);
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

  float dt = (now - lastFrame) / 1000.0f;
  if (dt > 0.1f) dt = 0.016f;
  lastFrame = now;

  // 1. Futterteilchen absinken lassen (stoppen am Boden bei Y = 162)
  for (int i = 0; i < MAX_FOOD; i++) {
    if (pellets[i].active && pellets[i].y < 162.0f) {
      pellets[i].y += pellets[i].speed * dt;
      pellets[i].x += sin(pellets[i].y * 0.12f + i) * 6.0f * dt;
    }
  }

  // 2. Fisch und Seegras aktualisieren
  redFish.update(dt, pellets, MAX_FOOD);
  blueFish.update(dt, pellets, MAX_FOOD);
  seaweed.update(dt);

  // 3. Luftblasen bis ganz über den oberen Rand aufsteigen lassen
  for (int i = 0; i < 4; i++) {
    bubbles[i].y -= bubbles[i].speed * dt;
    if (bubbles[i].y < -5) {
      bubbles[i].y = redFish.y - 4;
      bubbles[i].x = (redFish.dir == 1) ? (redFish.x + 66) : (redFish.x - 4);
      bubbles[i].radius = random(2, 6);
      bubbles[i].speed = 13.0f + bubbles[i].radius * 3.0f;
    }
  }

  // 4. Linke und rechte Bildschirmhälfte senden
  drawScene(0);
  half.pushSprite(0, 0);

  drawScene(-160);
  half.pushSprite(160, 0);
}