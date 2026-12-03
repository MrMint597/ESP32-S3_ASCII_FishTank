#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>

class Decor {
public:
  Decor();
  void update(float dt);
  void draw(TFT_eSprite &sprite, int offsetX);

  // Gibt genau einmal true zurück, sobald sich die Muschel öffnet
  bool consumeClamBubble(float &outX, float &outY);

private:
  float phase;
  bool clamWasOpen;
  bool clamBubblePending;

  void drawFloorLine(TFT_eSprite &sprite, int offsetX);
  void drawAnemone(TFT_eSprite &sprite, int x, int offsetX);
  void drawClam(TFT_eSprite &sprite, int x, int offsetX);
  void drawCoral(TFT_eSprite &sprite, int x, int offsetX);
};