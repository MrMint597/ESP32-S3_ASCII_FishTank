#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include "Fish.h"

struct Sparkle {
  float x;
  float y;
  float vx;
  float vy;
  float life;
  char symbol;
  uint16_t color;
};

class Decor {
public:
  Decor();
  void update(float dt, Food pellets[], int maxFood);
  void draw(TFT_eSprite &sprite, int offsetX);

  bool consumeClamBubble(float &outX, float &outY);

private:
  float phase;

  // Miesmuschel & Glitzerpartikel
  bool clamWasOpen;
  bool clamBubblePending;
  int clamOpenCount;
  static const int MAX_SPARKLES = 8;
  Sparkle sparkles[MAX_SPARKLES];

  // Bodenputz-Krabbe
  bool crabActive;
  float crabX;
  int crabDir;
  float crabSpawnTimer;
  float crabEatTimer;

  // Flaschenpost
  bool bottleActive;
  float bottleX;
  float bottleY;
  float bottleSpawnTimer;
  float bottleRestTimer;

  void spawnClamSparkles(float x, float y);
  void drawFloorLine(TFT_eSprite &sprite, int offsetX);
  void drawAnemone(TFT_eSprite &sprite, int x, int offsetX);
  void drawClam(TFT_eSprite &sprite, int x, int offsetX);
  void drawSparkles(TFT_eSprite &sprite, int offsetX);
  void drawCoral(TFT_eSprite &sprite, int x, int offsetX);
  void drawBottle(TFT_eSprite &sprite, int offsetX);
  void drawCrab(TFT_eSprite &sprite, int offsetX);
};