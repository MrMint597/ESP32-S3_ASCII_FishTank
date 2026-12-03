#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>

// Futterteilchen als ASCII-Zeichen ('.', 'o', '*', '+')
struct Food {
  float x;
  float y;
  float speed;
  uint8_t type;
  bool active;
};

class Fish {
public:
  float x;
  float y;
  int dir;               // 1 = rechts, -1 = links
  float speed;           // Normale Schwimmgeschwindigkeit in px/s
  float baseY;           // Mittlere Schwimmtiefe
  uint16_t color;        // Farbe in RGB565
  bool small;            // true = kleine Variante (FreeSans9pt7b)

  Fish(float startX, float startY, float swimSpeed, uint16_t fishColor, bool isSmall = false);

  void update(float dt, Food pellets[], int maxFood, int reservedFood = -1);
  void draw(TFT_eSprite &sprite, int offsetX);

  float getMouthX() const;
  int getTargetFood() const { return targetFood; }

private:
  float width;           // Gesamtbreite in Pixeln (62 px normal, 46 px klein)
  float wigglePhase;
  float depthPhase;
  int targetFood;        // Index des anvisierten Futterkorns (-1 = keins)
  float eatTimer;        // Countdown für die Kau-Animation
  bool mouthOpen;        // Aktueller Maulzustand (< oder >)

  int getCharY(int currentBaseY, float phase, int index, int direction);
};