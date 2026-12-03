#include <Arduino.h>
#include <TFT_eSPI.h>
#include "Fish.h"
#include "Seaweed.h"
#include "Decor.h"

TFT_eSPI tft = TFT_eSPI();
// Halbe Bildschirmbreite (160 x 170 px) verhindert den Bus-Überlauf rechts
TFT_eSprite half = TFT_eSprite(&tft);

// Hilfsfunktion für RGB565-Farben bei globalen Instanzen
constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

// Pin-Belegung der beiden Onboard-Tasten des LILYGO T-Display-S3
const int BTN_SINGLE_FEED = 0;   // BOOT-Taste: 1 Futterteilchen
const int BTN_MULTI_FEED  = 14;  // User-Taste: 3 Futterteilchen

bool lastBtn0 = HIGH;
bool lastBtn14 = HIGH;
unsigned long lastPressTime = 0;

// Instanzen unserer Klassen
Seaweed seaweed;
Decor decor;

const int NUM_FISH = 2;
Fish fishes[NUM_FISH] = {
  Fish(20.0f,  92.0f, 36.0f, rgb565(0xE2, 0x5D, 0x5F), false),             // Großer korallenroter Fisch
  Fish(115.0f, 118.0f, 32.0f, rgb565(0xFF, 0x6B, 0x1A), TFT_WHITE, true), // Kleiner Clownfisch (Orange/Weiß)
  //Fish(220.0f, 64.0f, 29.0f, rgb565(0x4E, 0xCD, 0xC4), true)              // Kleiner türkiser Fisch
};

// Luftblasen der Fische + eigene Blase für die Miesmuschel
struct Bubble {
  float x;
  float y;
  float speed;
  int radius;
  bool active;
};

Bubble bubbles[5] = {
  {110, 85, 19.0f, 2, true},
  {145, 55, 25.0f, 4, true},
  {190, 110, 22.0f, 3, true},
  {230, 40, 28.0f, 5, true},
  {75, 130, 21.0f, 2, true}
};

Bubble clamBubble = {159.0f, 157.0f, 22.0f, 3, false};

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

  // 1. Bodendeko (Sand, Kiesel, Anemone, Muschel, Koralle) ganz hinten
  decor.draw(half, offsetX);

  // 2. Wiegendes Seegras
  seaweed.draw(half, offsetX);

  // 3. ASCII-Futterteilchen
  drawFood(offsetX);

  // 4. Alle Fische zeichnen
  for (int i = 0; i < NUM_FISH; i++) {
    fishes[i].draw(half, offsetX);
  }

  // 5. Luftblasen der Fische + Muschelblase in leichtem Cyan / Hellblau
  uint16_t bubbleColor = half.color565(0x8C, 0xEC, 0xFF);
  for (int i = 0; i < 5; i++) {
    int wobbleX = (int)(bubbles[i].x + sin(bubbles[i].y * 0.06f + i) * 2.2f);
    half.drawSmoothCircle(wobbleX + offsetX, (int)bubbles[i].y,
                          bubbles[i].radius, bubbleColor, 0x00FFFFFF);
  }

  if (clamBubble.active) {
    int wobbleX = (int)(clamBubble.x + sin(clamBubble.y * 0.08f) * 2.5f);
    half.drawSmoothCircle(wobbleX + offsetX, (int)clamBubble.y,
                          clamBubble.radius, bubbleColor, 0x00FFFFFF);
  }
}

void setup() {
  pinMode(15, OUTPUT);
  digitalWrite(15, HIGH);

  pinMode(BTN_SINGLE_FEED, INPUT_PULLUP);
  pinMode(BTN_MULTI_FEED, INPUT_PULLUP);

  randomSeed(esp_random());

  for (int i = 0; i < MAX_FOOD; i++) {
    pellets[i].active = false;
  }

  tft.init();
  tft.setRotation(3);

  half.createSprite(160, 170);

  // Türkisen Fisch direkt zum Start nach links schwimmen lassen
  fishes[2].dir = -1;

  lastFrame = millis();
}

void loop() {
  handleButtons();

  unsigned long now = millis();
  if (now - lastFrame < 16) return;

  float dt = (now - lastFrame) / 1000.0f;
  if (dt > 0.1f) dt = 0.016f;
  lastFrame = now;

  // 1. Futterteilchen absinken lassen (stoppen am Boden bei Y = 160)
  for (int i = 0; i < MAX_FOOD; i++) {
    if (pellets[i].active && pellets[i].y < 160.0f) {
      pellets[i].y += pellets[i].speed * dt;
      pellets[i].x += sin(pellets[i].y * 0.12f + i) * 6.0f * dt;
    }
  }

  // 2. Alle Fische aktualisieren und Futterziele untereinander aufteilen
  uint16_t claimedMask = 0;
  for (int i = 0; i < NUM_FISH; i++) {
    fishes[i].update(dt, pellets, MAX_FOOD, claimedMask);
    int target = fishes[i].getTargetFood();
    if (target != -1) {
      claimedMask |= (1 << target);
    }
  }

  // 3. Seegras und Bodendeko aktualisieren
  seaweed.update(dt);
  decor.update(dt);

  // Prüfen, ob sich die Muschel gerade geöffnet hat
  float bx, by;
  if (decor.consumeClamBubble(bx, by)) {
    clamBubble.x = bx;
    clamBubble.y = by;
    clamBubble.radius = 3;
    clamBubble.speed = 22.0f;
    clamBubble.active = true;
  }

  // 4. Luftblasen der Fische aufsteigen lassen
  for (int i = 0; i < 5; i++) {
    bubbles[i].y -= bubbles[i].speed * dt;
    if (bubbles[i].y < -5) {
      int fIdx = random(0, NUM_FISH);
      bubbles[i].y = fishes[fIdx].y - 4.0f;
      bubbles[i].x = fishes[fIdx].getMouthX() + (fishes[fIdx].dir * 4.0f);
      bubbles[i].radius = fishes[fIdx].small ? random(2, 4) : random(2, 6);
      bubbles[i].speed = 13.0f + bubbles[i].radius * 3.0f;
    }
  }

  // Muschelblase aufsteigen lassen, bis sie oben aus dem Bild verschwindet
  if (clamBubble.active) {
    clamBubble.y -= clamBubble.speed * dt;
    if (clamBubble.y < -5) {
      clamBubble.active = false;
    }
  }

  // 5. Linke und rechte Bildschirmhälfte senden
  drawScene(0);
  half.pushSprite(0, 0);

  drawScene(-160);
  half.pushSprite(160, 0);
}