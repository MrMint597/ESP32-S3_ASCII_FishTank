#include <Arduino.h>
#include <TFT_eSPI.h>
#include "Fish.h"
#include "Seaweed.h"
#include "Decor.h"

TFT_eSPI tft = TFT_eSPI();
// Halbe Bildschirmbreite (160 x 170 px) verhindert den Bus-Überlauf rechts
TFT_eSprite half = TFT_eSprite(&tft);

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

// Pin-Belegung des LILYGO T-Display-S3
const int BTN_SINGLE_FEED = 0;   // BOOT-Taste: 1 Futterteilchen
const int BTN_MULTI_FEED  = 14;  // User-Taste: 3 Futterteilchen
const int PIN_BACKLIGHT   = 38;  // PWM-Hintergrundbeleuchtung für Nachtmodus

bool lastBtn0 = HIGH;
bool lastBtn14 = HIGH;
unsigned long btn0DownTime = 0;
unsigned long btn14DownTime = 0;
bool comboHandled = false;
bool longPressHandled = false;

// Nachtmodus & Interaktions-Timer
bool nightMode = false;
unsigned long lastInteractionTime = 0;
const unsigned long AUTO_NIGHT_TIMEOUT_MS = 180000UL; // 3 Minuten

// Glas-Klopfen & Fisch-Smalltalk
float knockTimer = 0.0f;
float chatTimer = 0.0f;
float chatCooldown = 3.0f;
const char* chatText = "blub";

// Instanzen unserer Klassen
Seaweed seaweed;
Decor decor;

const int NUM_FISH = 2;
Fish fishes[NUM_FISH] = {
  Fish(20.0f,  92.0f, 36.0f, rgb565(0xE2, 0x5D, 0x5F), false),            // Großer korallenroter Fisch
  Fish(195.0f, 112.0f, 31.0f, rgb565(0xFF, 0x6B, 0x1A), TFT_WHITE, true) // Kleiner Clownfisch (Orange/Weiß)
};

// Luftblasen der Fische + Muschelblase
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

Bubble clamBubble = {159.0f, 153.0f, 22.0f, 3, false};

// Futter-Vorrat
const int MAX_FOOD = 16;
Food pellets[MAX_FOOD];

unsigned long lastFrame = 0;

void setNightMode(bool enabled) {
  nightMode = enabled;
  analogWrite(PIN_BACKLIGHT, nightMode ? 45 : 255);
}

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

void handleButtons() {
  bool btn0 = digitalRead(BTN_SINGLE_FEED);
  bool btn14 = digitalRead(BTN_MULTI_FEED);
  unsigned long now = millis();

  // Startzeitpunkt beim Drücken merken
  if (lastBtn0 == HIGH && btn0 == LOW) {
    btn0DownTime = now;
    lastInteractionTime = now;
  }
  if (lastBtn14 == HIGH && btn14 == LOW) {
    btn14DownTime = now;
    lastInteractionTime = now;
  }

  // 1. Beide Tasten gleichzeitig -> Ans Glas klopfen!
  if (btn0 == LOW && btn14 == LOW && !comboHandled) {
    comboHandled = true;
    longPressHandled = true;
    if (nightMode) setNightMode(false);

    knockTimer = 0.55f;
    fishes[0].startle(72.0f);
    fishes[1].startle(245.0f);
  }

  // 2. Langer Tastendruck (> 700 ms) -> Nachtmodus umschalten
  if (!comboHandled && !longPressHandled) {
    bool held0  = (btn0 == LOW && (now - btn0DownTime > 700));
    bool held14 = (btn14 == LOW && (now - btn14DownTime > 700));
    if (held0 || held14) {
      longPressHandled = true;
      setNightMode(!nightMode);
    }
  }

  // 3. Kurzer Tastendruck beim Loslassen -> Füttern (und ggf. aus Nachtmodus wecken)
  if (!comboHandled && !longPressHandled) {
    if (lastBtn0 == LOW && btn0 == HIGH && (now - btn0DownTime > 30)) {
      if (nightMode) setNightMode(false);
      spawnFood(random(30, 290), 6.0f);
    }
    if (lastBtn14 == LOW && btn14 == HIGH && (now - btn14DownTime > 30)) {
      if (nightMode) setNightMode(false);
      float centerX = random(50, 270);
      spawnFood(centerX - 16.0f, 6.0f);
      spawnFood(centerX, 2.0f);
      spawnFood(centerX + 16.0f, 8.0f);
    }
  }

  // Flags zurücksetzen, sobald beide Tasten wieder losgelassen sind
  if (btn0 == HIGH && btn14 == HIGH) {
    comboHandled = false;
    longPressHandled = false;
  }

  // Automatischer Nachtmodus nach 3 Minuten ohne Tastendruck
  if (!nightMode && (now - lastInteractionTime > AUTO_NIGHT_TIMEOUT_MS)) {
    setNightMode(true);
  }

  lastBtn0 = btn0;
  lastBtn14 = btn14;
}

void drawFood(int offsetX) {
  uint16_t foodColor = half.color565(0xFF, 0xB8, 0x4D);
  const char* foodChars[4] = {".", "o", "*", "+"};

  half.setFreeFont(&FreeSans9pt7b);
  half.setTextColor(foodColor);
  half.setTextDatum(MC_DATUM);

  for (int i = 0; i < MAX_FOOD; i++) {
    if (!pellets[i].active) continue;
    int px = (int)pellets[i].x + offsetX;
    if (px < -12 || px > 172) continue;

    half.drawString(foodChars[pellets[i].type % 4], px, (int)pellets[i].y);
  }

  half.setTextDatum(TL_DATUM);
}

void drawScene(int offsetX) {
  // Hintergrund: Mitternachtsblau im Nachtmodus, sonst Schwarz
  uint16_t bgColor = nightMode ? half.color565(0x04, 0x0B, 0x1E) : TFT_BLACK;
  half.fillSprite(bgColor);

  // 1. Bodendeko (Sand, Anemone, Muschel, Glitzer, Koralle, Flaschenpost, Krabbe)
  decor.draw(half, offsetX);

  // 2. Wiegendes Seegras
  seaweed.draw(half, offsetX);

  // 3. ASCII-Futterteilchen
  drawFood(offsetX);

  // 4. Beide Fische zeichnen
  for (int i = 0; i < NUM_FISH; i++) {
    fishes[i].draw(half, offsetX);
  }

  // 5. Fisch-Smalltalk bei Begegnungen ('blub', '?', '<3')
  if (chatTimer > 0.0f) {
    float midX = (fishes[0].x + fishes[1].x + 54.0f) * 0.5f;
    float midY = min(fishes[0].y, fishes[1].y) - 18.0f - (1.4f - chatTimer) * 4.0f;
    int cx = (int)midX + offsetX;
    if (cx >= -30 && cx <= 190) {
      half.setFreeFont(&FreeSans9pt7b);
      half.setTextDatum(MC_DATUM);
      uint16_t chatColor = (chatText[0] == '<')
        ? half.color565(0xFF, 0x75, 0x97)
        : half.color565(0xD0, 0xF4, 0xFF);
      half.setTextColor(chatColor);
      half.drawString(chatText, cx, (int)midY);
      half.setTextDatum(TL_DATUM);
    }
  }

  // 6. Luftblasen (oder 'z'/'Z' im Nachtmodus)
  uint16_t bubbleColor = nightMode
    ? half.color565(0x9D, 0xB4, 0xFF)
    : half.color565(0x8C, 0xEC, 0xFF);

  for (int i = 0; i < 5; i++) {
    int wobbleX = (int)(bubbles[i].x + sin(bubbles[i].y * 0.06f + i) * 2.2f) + offsetX;
    if (wobbleX < -12 || wobbleX > 172) continue;

    if (nightMode) {
      half.setFreeFont(&FreeSans9pt7b);
      half.setTextDatum(MC_DATUM);
      half.setTextColor(bubbleColor);
      half.drawString((bubbles[i].radius >= 4) ? "Z" : "z", wobbleX, (int)bubbles[i].y);
      half.setTextDatum(TL_DATUM);
    } else {
      half.drawSmoothCircle(wobbleX, (int)bubbles[i].y,
                            bubbles[i].radius, bubbleColor, 0x00FFFFFF);
    }
  }

  if (clamBubble.active) {
    int wobbleX = (int)(clamBubble.x + sin(clamBubble.y * 0.08f) * 2.5f) + offsetX;
    if (wobbleX >= -12 && wobbleX <= 172) {
      half.drawSmoothCircle(wobbleX, (int)clamBubble.y,
                            clamBubble.radius, bubbleColor, 0x00FFFFFF);
    }
  }
}

void setup() {
  pinMode(15, OUTPUT);
  digitalWrite(15, HIGH);

  pinMode(PIN_BACKLIGHT, OUTPUT);
  analogWrite(PIN_BACKLIGHT, 255);

  pinMode(BTN_SINGLE_FEED, INPUT_PULLUP);
  pinMode(BTN_MULTI_FEED, INPUT_PULLUP);

  randomSeed(esp_random());

  for (int i = 0; i < MAX_FOOD; i++) {
    pellets[i].active = false;
  }

  tft.init();
  tft.setRotation(3);

  half.createSprite(160, 170);

  // Clownfisch direkt zum Start nach links schwimmen lassen
  fishes[1].dir = -1;

  lastInteractionTime = millis();
  lastFrame = millis();
}

void loop() {
  handleButtons();

  unsigned long now = millis();
  if (now - lastFrame < 16) return;

  float dt = (now - lastFrame) / 1000.0f;
  if (dt > 0.1f) dt = 0.016f;
  lastFrame = now;

  if (knockTimer > 0.0f) {
    knockTimer -= dt;
    if (knockTimer < 0.0f) knockTimer = 0.0f;
  }

  if (chatTimer > 0.0f) {
    chatTimer -= dt;
  }
  if (chatCooldown > 0.0f) {
    chatCooldown -= dt;
  }

  // 1. Futterteilchen absinken lassen (stoppen am Sandboden bei Y = 152)
  for (int i = 0; i < MAX_FOOD; i++) {
    if (pellets[i].active && pellets[i].y < 152.0f) {
      pellets[i].y += pellets[i].speed * dt;
      pellets[i].x += sin(pellets[i].y * 0.12f + i) * 6.0f * dt;
    }
  }

  // 2. Beide Fische aktualisieren und Futterziele aufteilen
  uint16_t claimedMask = 0;
  for (int i = 0; i < NUM_FISH; i++) {
    fishes[i].update(dt, pellets, MAX_FOOD, claimedMask, nightMode);
    int target = fishes[i].getTargetFood();
    if (target != -1) {
      claimedMask |= (1 << target);
    }
  }

  // 3. Fisch-Smalltalk prüfen, wenn sich beide Fische nahe kommen
  if (!nightMode && chatCooldown <= 0.0f &&
      !fishes[0].isStartled() && !fishes[1].isStartled() &&
      !fishes[0].isOverfed() && !fishes[1].isOverfed()) {
    float dx = abs((fishes[0].x + 31.0f) - (fishes[1].x + 23.0f));
    float dy = abs(fishes[0].y - fishes[1].y);
    if (dx < 68.0f && dy < 22.0f) {
      const char* phrases[3] = {"blub", "?", "<3"};
      chatText = phrases[random(0, 3)];
      chatTimer = 1.4f;
      chatCooldown = 10.0f;
    }
  }

  // 4. Seegras und Bodendeko (inkl. Krabbe, Flaschenpost, Glitzer) aktualisieren
  seaweed.update(dt);
  decor.update(dt, pellets, MAX_FOOD);

  float bx, by;
  if (decor.consumeClamBubble(bx, by)) {
    clamBubble.x = bx;
    clamBubble.y = by;
    clamBubble.radius = 3;
    clamBubble.speed = 22.0f;
    clamBubble.active = true;
  }

  // 5. Luftblasen der Fische aufsteigen lassen
  for (int i = 0; i < 5; i++) {
    bubbles[i].y -= bubbles[i].speed * dt;
    if (bubbles[i].y < -5) {
      int fIdx = random(0, NUM_FISH);
      bubbles[i].y = fishes[fIdx].y - 4.0f;
      bubbles[i].x = fishes[fIdx].getMouthX() + (fishes[fIdx].dir * 4.0f);
      bubbles[i].radius = fishes[fIdx].small ? random(2, 4) : random(2, 6);
      bubbles[i].speed = nightMode ? 11.0f : (13.0f + bubbles[i].radius * 3.0f);
    }
  }

  if (clamBubble.active) {
    clamBubble.y -= clamBubble.speed * dt;
    if (clamBubble.y < -5) {
      clamBubble.active = false;
    }
  }

  // 6. Linke und rechte Bildschirmhälfte senden (inkl. Wackel-Effekt beim Klopfen)
  int shakeX = (knockTimer > 0.0f) ? (int)(sin(knockTimer * 55.0f) * (knockTimer * 10.0f)) : 0;

  drawScene(0 + shakeX);
  half.pushSprite(0, 0);

  drawScene(-160 + shakeX);
  half.pushSprite(160, 0);
}