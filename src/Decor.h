#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>

class Decor {
public:
  Decor();
  void update(float dt);
  void draw(TFT_eSprite &sprite, int offsetX);

private:
  float phase;

  void drawFloorLine(TFT_eSprite &sprite, int offsetX);
  void drawAnemone(TFT_eSprite &sprite, int x, int offsetX);
  void drawClam(TFT_eSprite &sprite, int x, int offsetX);
  void drawCoral(TFT_eSprite &sprite, int x, int offsetX);
};