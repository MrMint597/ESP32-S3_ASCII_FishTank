#include "Fish.h"

Fish::Fish(float startX, float startY, float swimSpeed, uint16_t fishColor, bool isSmall) {
  x = startX;
  y = startY;
  baseY = startY;
  speed = swimSpeed;
  small = isSmall;

  for (int i = 0; i < 7; i++) {
    charColors[i] = fishColor;
  }

  width = small ? 46.0f : 62.0f;
  dir = 1;
  wigglePhase = 0.0f;
  depthPhase = 0.0f;
  targetFood = -1;
  eatTimer = 0.0f;
  mouthOpen = false;

  eatenCount = 0;
  maxCapacity = small ? 3 : 6;
  digestTimer = 0.0f;
  overfedTimer = 0.0f;
}

Fish::Fish(float startX, float startY, float swimSpeed, uint16_t mainColor, uint16_t stripeColor, bool isSmall)
  : Fish(startX, startY, swimSpeed, mainColor, isSmall) {
  // Gerade Indizes = Hauptfarbe (Orange), ungerade Indizes = Streifen (Weiß)
  for (int i = 0; i < 7; i++) {
    charColors[i] = (i % 2 == 0) ? mainColor : stripeColor;
  }
}

float Fish::getMouthX() const {
  return (dir == 1) ? (x + width) : x;
}

int Fish::getCharY(int currentBaseY, float phase, int index, int direction) {
  float scale = small ? 0.75f : 1.0f;
  // Wenn der Fisch überfressen ist, schlängelt er nur noch ganz träge
  if (overfedTimer > 0.0f) {
    scale *= 0.35f;
  }

  if (direction == 1) {
    float amplitude = (1.6f + (6 - index) * 0.45f) * scale;
    return currentBaseY + (int)(sin(phase + index * 0.75f) * amplitude);
  } else {
    float amplitude = (1.6f + index * 0.45f) * scale;
    return currentBaseY + (int)(sin(phase - index * 0.75f) * amplitude);
  }
}

void Fish::update(float dt, Food pellets[], int maxFood, uint16_t claimedMask) {
  if (eatTimer > 0.0f) {
    eatTimer -= dt;
    if (eatTimer < 0.0f) eatTimer = 0.0f;
  }

  // Sonderzustand: Fisch hat zu viel gegessen und treibt benommen an der Oberfläche
  if (overfedTimer > 0.0f) {
    overfedTimer -= dt;
    targetFood = -1;
    mouthOpen = false;

    // Sanft nach oben an die Wasseroberfläche steigen
    float surfaceY = small ? 13.0f : 15.0f;
    y += (surfaceY - y) * 2.5f * dt;

    // Langsames Treiben an der Oberfläche
    float maxTurnX = 308.0f - width;
    x += dir * (speed * 0.25f) * dt;
    if (x > maxTurnX) dir = -1;
    if (x < 10.0f)    dir = 1;

    wigglePhase += 1.8f * dt;

    if (overfedTimer <= 0.0f) {
      overfedTimer = 0.0f;
      eatenCount = 0; // Magen wieder leer, Fisch taucht zurück in seine Schwimmtiefe
    }

    x = constrain(x, 8.0f, 310.0f - width);
    y = constrain(y, 12.0f, 156.0f);
    return;
  }

  // Normale Verdauung: alle 4,5 Sekunden baut sich ein gefressenes Teilchen ab
  if (eatenCount > 0) {
    digestTimer += dt;
    if (digestTimer >= 4.5f) {
      digestTimer = 0.0f;
      eatenCount--;
    }
  }

  float centerOffset = width * 0.5f;
  float fishCenterX = x + centerOffset;
  float mouthX = getMouthX();

  if (targetFood != -1 && !pellets[targetFood].active) {
    targetFood = -1;
  }

  float currentTargetDistSq = 999999.0f;
  if (targetFood != -1) {
    float dx = pellets[targetFood].x - fishCenterX;
    float dy = pellets[targetFood].y - y;
    currentTargetDistSq = dx * dx + dy * dy;
  }

  // 1. Zuerst nach unbeanspruchtem Futter suchen
  for (int i = 0; i < maxFood; i++) {
    if (!pellets[i].active) continue;
    if ((claimedMask & (1 << i)) != 0) continue;

    float dx = pellets[i].x - fishCenterX;
    float dy = pellets[i].y - y;
    float distSq = dx * dx + dy * dy;

    if (targetFood == -1 || distSq < currentTargetDistSq * 0.45f) {
      targetFood = i;
      currentTargetDistSq = distSq;
    }
  }

  // 2. Fallback: Wenn alle aktiven Körner schon anvisiert sind, trotzdem mitschwimmen
  if (targetFood == -1) {
    for (int i = 0; i < maxFood; i++) {
      if (!pellets[i].active) continue;
      float dx = pellets[i].x - fishCenterX;
      float dy = pellets[i].y - y;
      float distSq = dx * dx + dy * dy;

      if (distSq < currentTargetDistSq) {
        targetFood = i;
        currentTargetDistSq = distSq;
      }
    }
  }

  // 3. Schwimmbewegung ausführen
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

    float biteRange = small ? 10.0f : 12.0f;
    if ((abs(dxMouth) < biteRange || abs(dxCenter) < (biteRange + 1.0f)) && abs(dy) < 11.0f) {
      pellets[targetFood].active = false;
      targetFood = -1;
      eatTimer = 0.35f;

      eatenCount++;
      digestTimer = 0.0f;
      if (eatenCount >= maxCapacity) {
        overfedTimer = 5.0f;
        eatTimer = 0.0f;
      }
    }
  } else {
    float maxTurnX = 308.0f - width;
    x += dir * speed * dt;
    if (x > maxTurnX) dir = -1;
    if (x < 10.0f)    dir = 1;

    depthPhase += (small ? 0.75f : 0.6f) * dt;
    float patrolY = baseY + sin(depthPhase) * (small ? 36.0f : 42.0f);
    y += (patrolY - y) * 3.0f * dt;
    wigglePhase += (small ? 4.8f : 4.0f) * dt;
  }

  x = constrain(x, 8.0f, 310.0f - width);
  y = constrain(y, 12.0f, 156.0f);

  // 4. Maulzustand bestimmen
  float updatedMouthX = getMouthX();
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
  const char* eyeChar = (overfedTimer > 0.0f) ? "x" : "o";
  const char* charsRight[7] = {">", "<", "(", "(", "(", eyeChar, mouthOpen ? "<" : ">"};
  const char* charsLeft[7]  = {mouthOpen ? ">" : "<", eyeChar, ")", ")", ")", ">", "<"};
  const char** chars = (dir == 1) ? charsRight : charsLeft;

  const int bigRight[7]   = {0, 11, 22, 30, 38, 49, 62};
  const int bigLeft[7]    = {0, 13, 24, 32, 40, 51, 62};
  const int smallRight[7] = {0, 8, 16, 22, 28, 36, 46};
  const int smallLeft[7]  = {0, 10, 18, 24, 30, 38, 46};

  const int* offsets = small
    ? ((dir == 1) ? smallRight : smallLeft)
    : ((dir == 1) ? bigRight   : bigLeft);

  sprite.setFreeFont(small ? &FreeSans9pt7b : &FreeSans12pt7b);
  sprite.setTextDatum(MC_DATUM);

  int drawBaseX = (int)x + offsetX;
  int drawBaseY = (int)y;

  for (int i = 0; i < 7; i++) {
    int colorIdx = (dir == 1) ? i : (6 - i);
    sprite.setTextColor(charColors[colorIdx]);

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