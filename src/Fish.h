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

  Fish(float startX, float startY, float swimSpeed, uint16_t fishColor);

  void update(float dt, Food pellets[], int maxFood);
  void draw(TFT_eSprite &sprite, int offsetX);

private:
  float wigglePhase;
  float depthPhase;
  int targetFood;        // Index des anvisierten Futterkorns (-1 = keins)
  float eatTimer;        // Countdown für die Kau-Animation
  bool mouthOpen;        // Aktueller Maulzustand (< oder >)

  int getCharY(int baseY, float phase, int index, int direction);
};