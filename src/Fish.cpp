#include "Fish.h"

Fish::Fish(float startX, float startY, float swimSpeed, uint16_t fishColor) {
  x = startX;
  y = startY;
  baseY = startY;
  speed = swimSpeed;
  color = fishColor;

  dir = 1;
  wigglePhase = 0.0f;
  depthPhase = 0.0f;
  targetFood = -1;
  eatTimer = 0.0f;
  mouthOpen = false;
}

int Fish::getCharY(int currentBaseY, float phase, int index, int direction) {
  if (direction == 1) {
    float amplitude = 1.6f + (6 - index) * 0.45f;
    return currentBaseY + (int)(sin(phase + index * 0.75f) * amplitude);
  } else {
    float amplitude = 1.6f + index * 0.45f;
    return currentBaseY + (int)(sin(phase - index * 0.75f) * amplitude);
  }
}

void Fish::update(float dt, Food pellets[], int maxFood) {
  // Fress-Timer herunterzählen
  if (eatTimer > 0.0f) {
    eatTimer -= dt;
    if (eatTimer < 0.0f) eatTimer = 0.0f;
  }

  // Stabiles Ziel-Tracking über die Körpermitte des Fisches
  float fishCenterX = x + 31.0f;
  float mouthX = (dir == 1) ? (x + 62.0f) : x;

  if (targetFood != -1 && !pellets[targetFood].active) {
    targetFood = -1;
  }

  float currentTargetDistSq = 999999.0f;
  if (targetFood != -1) {
    float dx = pellets[targetFood].x - fishCenterX;
    float dy = pellets[targetFood].y - y;
    currentTargetDistSq = dx * dx + dy * dy;
  }

  for (int i = 0; i < maxFood; i++) {
    if (!pellets[i].active) continue;
    float dx = pellets[i].x - fishCenterX;
    float dy = pellets[i].y - y;
    float distSq = dx * dx + dy * dy;

    if (targetFood == -1 || distSq < currentTargetDistSq * 0.45f) {
      targetFood = i;
      currentTargetDistSq = distSq;
    }
  }

  // Fisch bewegen: gezielt zum eingeloggten Futter oder auf Patrouille
  if (targetFood != -1) {
    float dxCenter = pellets[targetFood].x - fishCenterX;
    float dxMouth  = pellets[targetFood].x - mouthX;
    float dy       = pellets[targetFood].y - y;

    if (dxCenter > 10.0f)       dir = 1;
    else if (dxCenter < -10.0f) dir = -1;

    float moveSpeedX = (abs(dxMouth) < 12.0f && abs(dy) > 10.0f) ? 10.0f : (speed + 16.0f);
    x += dir * moveSpeedX * dt;
    y += constrain(dy * 3.2f, -55.0f, 55.0f) * dt;
    wigglePhase += 6.0f * dt;

    // Futter fressen und Schnapp-Animation starten
    if ((abs(dxMouth) < 12.0f || abs(dxCenter) < 13.0f) && abs(dy) < 11.0f) {
      pellets[targetFood].active = false;
      targetFood = -1;
      eatTimer = 0.35f;
    }
  } else {
    x += dir * speed * dt;
    if (x > 246.0f) dir = -1;
    if (x < 10.0f)  dir = 1;

    depthPhase += 0.6f * dt;
    float patrolY = baseY + sin(depthPhase) * 42.0f;
    y += (patrolY - y) * 3.0f * dt;
    wigglePhase += 4.0f * dt;
  }

  x = constrain(x, 8.0f, 248.0f);
  y = constrain(y, 18.0f, 156.0f);

  // Maulzustand bestimmen (erst öffnen beim Annähern, dann zuschnappen & kauen)
  float updatedMouthX = (dir == 1) ? (x + 62.0f) : x;
  mouthOpen = false;
  if (eatTimer > 0.0f) {
    mouthOpen = ((int)(eatTimer * 14.0f) % 2 == 1);
  } else if (targetFood != -1 &&
             abs(pellets[targetFood].x - updatedMouthX) < 22.0f &&
             abs(pellets[targetFood].y - y) < 18.0f) {
    mouthOpen = true;
  }
}

void Fish::draw(TFT_eSprite &sprite, int offsetX) {
  const char* charsRight[7] = {">", "<", "(", "(", "(", "o", mouthOpen ? "<" : ">"};
  const char* charsLeft[7]  = {mouthOpen ? ">" : "<", "o", ")", ")", ")", ">", "<"};
  const char** chars = (dir == 1) ? charsRight : charsLeft;

  int offsetRight[7] = {0, 11, 22, 30, 38, 49, 62};
  int offsetLeft[7]  = {0, 13, 24, 32, 40, 51, 62};
  int* offsets = (dir == 1) ? offsetRight : offsetLeft;

  sprite.setFreeFont(&FreeSans12pt7b);
  sprite.setTextColor(color);
  sprite.setTextDatum(MC_DATUM);

  int drawBaseX = (int)x + offsetX;
  int drawBaseY = (int)y;

  for (int i = 0; i < 7; i++) {
    int charX = drawBaseX + offsets[i];
    if (mouthOpen) {
      if (dir == 1 && i == 6) charX += 1;
      if (dir == -1 && i == 0) charX -= 1;
    }

    int charY = getCharY(drawBaseY, wigglePhase, i, dir);
    sprite.drawString(chars[i], charX, charY);
  }

  sprite.setTextDatum(TL_DATUM);
}