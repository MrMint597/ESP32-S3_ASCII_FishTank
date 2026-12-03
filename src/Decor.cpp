#include "Decor.h"

Decor::Decor() {
  phase = 0.0f;
  clamWasOpen = false;
  clamBubblePending = false;
}

void Decor::update(float dt) {
  phase += 1.6f * dt;

  bool isOpen = sin(phase * 0.65f) > 0.75f;
  if (isOpen && !clamWasOpen) {
    clamBubblePending = true;
  }
  clamWasOpen = isOpen;
}

bool Decor::consumeClamBubble(float &outX, float &outY) {
  if (!clamBubblePending) return false;
  clamBubblePending = false;
  outX = 159.0f;
  outY = 152.0f;
  return true;
}

void Decor::drawFloorLine(TFT_eSprite &sprite, int offsetX) {
  uint16_t sandColor   = sprite.color565(0xB8, 0xA9, 0x82);
  uint16_t pebbleColor = sprite.color565(0x8A, 0x7F, 0x66);
  uint16_t grassColor  = sprite.color565(0x70, 0xE0, 0x00);

  sprite.setFreeFont(&FreeSans9pt7b);
  sprite.setTextDatum(MC_DATUM);

  // Alle Bodenzeichen auf einer gemeinsamen Grundlinie (Y ≈ 166)
  const char* pattern[] = {"_", "_", ".", "_", ",", "o", "_", ".", "_", ",", "_", "o"};
  const int patternLen = 12;

  int index = 0;
  for (int worldX = 6; worldX <= 314; worldX += 9) {
    int px = worldX + offsetX;
    if (px >= -12 && px <= 172) {
      const char* ch = pattern[index % patternLen];

      if (ch[0] == 'o') {
        sprite.setTextColor(pebbleColor);
        sprite.drawString(ch, px, 161);
      } else {
        sprite.setTextColor(sandColor);
        sprite.drawString(ch, px, 158);
      }
    }
    index++;
  }

  // Grasbüschel 'w' sitzen genau auf den flachen '_'-Stellen (X = 60 und X = 276)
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

  // Fuß 4 Pixel höher, damit er nicht mehr in die Sandlinie schneidet
  sprite.setTextColor(baseColor);
  sprite.drawString("(_)", x + offsetX, 155);

  const int spreadX[4] = {-11, -4, 4, 11};
  const int heightY[4] = {143, 139, 140, 144};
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
    sprite.drawString("(  )", x + offsetX, 156);
    sprite.setTextColor(pearlColor);
    sprite.drawString("o", x + offsetX, 156);
  } else {
    sprite.drawString("(__)", x + offsetX, 157);
  }
}

void Decor::drawCoral(TFT_eSprite &sprite, int x, int offsetX) {
  uint16_t coralColor = sprite.color565(0xB3, 0x88, 0xFF);

  sprite.setFreeFont(&FreeSans9pt7b);
  sprite.setTextColor(coralColor);
  sprite.setTextDatum(MC_DATUM);

  // Stamm 4 Pixel höher direkt auf dem Sandboden
  sprite.drawString("|", x + offsetX, 153);
  sprite.drawString("Y", x + offsetX, 142);
  sprite.drawString("v", x - 6 + offsetX, 131);
  sprite.drawString("v", x + 6 + offsetX, 131);
}

void Decor::draw(TFT_eSprite &sprite, int offsetX) {
  drawFloorLine(sprite, offsetX);
  drawAnemone(sprite, 101, offsetX);
  drawClam(sprite, 159, offsetX);
  drawCoral(sprite, 216, offsetX);
  sprite.setTextDatum(TL_DATUM);
}