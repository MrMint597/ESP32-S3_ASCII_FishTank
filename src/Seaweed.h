#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>

class Seaweed {
public:
  Seaweed();

  void update(float dt);
  void draw(TFT_eSprite &sprite, int offsetX);

private:
  float currentPhase;
  const int baseX[6] = {24, 72, 130, 188, 245, 294};
  const int segments[6] = {4, 3, 5, 4, 3, 5};
};