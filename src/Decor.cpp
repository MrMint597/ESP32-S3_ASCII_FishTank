#include "Decor.h"

Decor::Decor() {
  phase = 0.0f;

  clamWasOpen = false;
  clamBubblePending = false;
  clamOpenCount = 0;
  for (int i = 0; i < MAX_SPARKLES; i++) {
    sparkles[i].life = 0.0f;
  }

  crabActive = false;
  crabX = -18.0f;
  crabDir = 1;
  crabSpawnTimer = 10.0f;
  crabEatTimer = 0.0f;

  bottleActive = false;
  bottleX = 120.0f;
  bottleY = 8.0f;
  bottleSpawnTimer = 14.0f;
  bottleRestTimer = 0.0f;
}

void Decor::spawnClamSparkles(float x, float y) {
  const uint16_t colors[3] = {0xFFE0, 0x8F7F, 0xFDB8}; // Gold, Hellcyan, Warmweiß
  int spawned = 0;
  for (int i = 0; i < MAX_SPARKLES && spawned < 6; i++) {
    if (sparkles[i].life <= 0.0f) {
      sparkles[i].x = x + random(-5, 6);
      sparkles[i].y = y;
      sparkles[i].vx = random(-15, 16);
      sparkles[i].vy = -random(18, 32);
      sparkles[i].life = 1.35f;
      sparkles[i].symbol = (spawned % 2 == 0) ? '*' : '+';
      sparkles[i].color = colors[spawned % 3];
      spawned++;
    }
  }
}

void Decor::update(float dt, Food pellets[], int maxFood) {
  phase += 1.6f * dt;

  // 1. Miesmuschel & Glitzer-Schwall
  bool isOpen = sin(phase * 0.65f) > 0.75f;
  if (isOpen && !clamWasOpen) {
    clamBubblePending = true;
    clamOpenCount++;
    if (clamOpenCount % 2 == 0) {
      spawnClamSparkles(159.0f, 152.0f);
    }
  }
  clamWasOpen = isOpen;

  for (int i = 0; i < MAX_SPARKLES; i++) {
    if (sparkles[i].life > 0.0f) {
      sparkles[i].x += sparkles[i].vx * dt;
      sparkles[i].y += sparkles[i].vy * dt;
      sparkles[i].life -= dt;
    }
  }

  // 2. Krabbe als Bodenputzkolonne
  if (crabEatTimer > 0.0f) {
    crabEatTimer -= dt;
  }

  if (!crabActive) {
    crabSpawnTimer -= dt;
    // Wenn Futter am Boden liegt, rückt die Putzkolonne schneller aus
    for (int i = 0; i < maxFood; i++) {
      if (pellets[i].active && pellets[i].y >= 148.0f && crabSpawnTimer > 3.5f) {
        crabSpawnTimer = 3.0f;
        break;
      }
    }

    if (crabSpawnTimer <= 0.0f) {
      crabActive = true;
      if (random(0, 2) == 0) {
        crabX = -18.0f;
        crabDir = 1;
      } else {
        crabX = 338.0f;
        crabDir = -1;
      }
    }
  } else {
    crabX += crabDir * 22.0f * dt;

    // Abgesunkenes Futter aufsammeln
    for (int i = 0; i < maxFood; i++) {
      if (pellets[i].active && pellets[i].y >= 148.0f) {
        if (abs(pellets[i].x - crabX) < 13.0f) {
          pellets[i].active = false;
          crabEatTimer = 0.4f;
        }
      }
    }

    if ((crabDir == 1 && crabX > 342.0f) || (crabDir == -1 && crabX < -22.0f)) {
      crabActive = false;
      crabSpawnTimer = 22.0f;
    }
  }

  // 3. Flaschenpost sinkt von oben auf den Sandboden
  if (!bottleActive) {
    bottleSpawnTimer -= dt;
    if (bottleSpawnTimer <= 0.0f) {
      bottleActive = true;
      bottleX = random(38, 282);
      bottleY = 8.0f;
      bottleRestTimer = 10.0f;
    }
  } else {
    if (bottleY < 155.0f) {
      bottleY += 13.0f * dt;
      bottleX += sin(bottleY * 0.1f) * 5.0f * dt;
    } else {
      bottleRestTimer -= dt;
      if (bottleRestTimer <= 0.0f) {
        bottleActive = false;
        bottleSpawnTimer = 28.0f;
      }
    }
  }
}

bool Decor::consumeClamBubble(float &outX, float &outY) {
  if (!clamBubblePending) return false;
  clamBubblePending = false;
  outX = 159.0f;
  outY = 153.0f;
  return true;
}

void Decor::drawFloorLine(TFT_eSprite &sprite, int offsetX) {
  uint16_t sandColor  = sprite.color565(0xB8, 0xA9, 0x82);
  uint16_t grassColor = sprite.color565(0x70, 0xE0, 0x00);

  sprite.setFreeFont(&FreeSans9pt7b);
  sprite.setTextDatum(MC_DATUM);

  const char* pattern[] = {"_", "_", ".", "_", ",", "_", "_", ".", "_", ",", "_", "_"};
  const int patternLen = 12;

  sprite.setTextColor(sandColor);
  int index = 0;
  for (int worldX = 6; worldX <= 314; worldX += 9) {
    int px = worldX + offsetX;
    if (px >= -12 && px <= 172) {
      sprite.drawString(pattern[index % patternLen], px, 158);
    }
    index++;
  }

  sprite.setTextColor(grassColor);
  const int tuftX[] = {60, 276};
  for (int i = 0; i < 2; i++) {
    int px = tuftX[i] + offsetX;
    if (px >= -12 && px <= 172) {
      sprite.drawString("w", px, 160);
    }
  }
}

void Decor::drawAnemone(TFT_eSprite &sprite, int x, int offsetX) {
  uint16_t baseColor = sprite.color565(0xD9, 0x4E, 0x8C);
  uint16_t tipColor  = sprite.color565(0xFF, 0xB3, 0xD9);

  sprite.setFreeFont(&FreeSans9pt7b);
  sprite.setTextDatum(MC_DATUM);

  sprite.setTextColor(baseColor);
  sprite.drawString("(_)", x + offsetX, 157);

  const int spreadX[4] = {-11, -4, 4, 11};
  const int heightY[4] = {145, 141, 142, 146};
  const char* stems[4] = {"(", "(", ")", ")"};

  for (int i = 0; i < 4; i++) {
    int sway = (int)(sin(phase + i * 0.8f) * 2.0f);
    int tx = x + spreadX[i] + sway + offsetX;
    int ty = heightY[i];

    sprite.setTextColor(baseColor);
    sprite.drawString(stems[i], tx, ty);

    sprite.setTextColor(tipColor);
    sprite.drawString("*", tx, ty - 8);
  }
}

void Decor::drawClam(TFT_eSprite &sprite, int x, int offsetX) {
  uint16_t shellColor = sprite.color565(0x8D, 0x99, 0xAE);
  uint16_t pearlColor = sprite.color565(0xFF, 0xF3, 0xB0);

  sprite.setFreeFont(&FreeSans9pt7b);
  sprite.setTextDatum(MC_DATUM);

  sprite.setTextColor(shellColor);
  if (clamWasOpen) {
    sprite.drawString("(  )", x + offsetX, 157);
    sprite.setTextColor(pearlColor);
    sprite.drawString("o", x + offsetX, 157);
  } else {
    sprite.drawString("(__)", x + offsetX, 158);
  }
}

void Decor::drawSparkles(TFT_eSprite &sprite, int offsetX) {
  sprite.setFreeFont(&FreeSans9pt7b);
  sprite.setTextDatum(MC_DATUM);

  for (int i = 0; i < MAX_SPARKLES; i++) {
    if (sparkles[i].life <= 0.0f) continue;
    int sx = (int)sparkles[i].x + offsetX;
    if (sx < -12 || sx > 172) continue;

    char buf[2] = {sparkles[i].symbol, '\0'};
    sprite.setTextColor(sparkles[i].color);
    sprite.drawString(buf, sx, (int)sparkles[i].y);
  }
}

void Decor::drawCoral(TFT_eSprite &sprite, int x, int offsetX) {
  uint16_t coralColor = sprite.color565(0xB3, 0x88, 0xFF);

  sprite.setFreeFont(&FreeSans9pt7b);
  sprite.setTextColor(coralColor);
  sprite.setTextDatum(MC_DATUM);

  sprite.drawString("|", x + offsetX, 157);
  sprite.drawString("Y", x + offsetX, 146);
  sprite.drawString("v", x - 6 + offsetX, 135);
  sprite.drawString("v", x + 6 + offsetX, 135);
}

void Decor::drawBottle(TFT_eSprite &sprite, int offsetX) {
  if (!bottleActive) return;

  int bx = (int)bottleX + offsetX;
  if (bx < -25 || bx > 185) return;

  sprite.setFreeFont(&FreeSans9pt7b);
  sprite.setTextDatum(MC_DATUM);
  sprite.setTextColor(sprite.color565(0x64, 0xDF, 0xDF));
  sprite.drawString("[=o]", bx, (int)bottleY);
}

void Decor::drawCrab(TFT_eSprite &sprite, int offsetX) {
  if (!crabActive) return;

  int cx = (int)crabX + offsetX;
  if (cx < -30 || cx > 190) return;

  sprite.setFreeFont(&FreeSans9pt7b);
  sprite.setTextDatum(MC_DATUM);
  sprite.setTextColor(sprite.color565(0xFF, 0x59, 0x38));

  bool step = ((int)(phase * 7.0f) % 2 == 0);
  const char* crabSprite = (crabEatTimer > 0.0f)
    ? "V(o_o)V"
    : (step ? "v(o_o)v" : "-(o_o)-");

  sprite.drawString(crabSprite, cx, 157);
}

void Decor::draw(TFT_eSprite &sprite, int offsetX) {
  drawFloorLine(sprite, offsetX);
  drawAnemone(sprite, 101, offsetX);
  drawClam(sprite, 159, offsetX);
  drawSparkles(sprite, offsetX);
  drawCoral(sprite, 216, offsetX);
  drawBottle(sprite, offsetX);
  drawCrab(sprite, offsetX);
  sprite.setTextDatum(TL_DATUM);
}