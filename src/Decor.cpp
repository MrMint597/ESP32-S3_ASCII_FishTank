#include "Decor.h"

Decor::Decor() {
  phase = 0.0f;
  clamWasOpen = false;
  clamBubblePending = false;
}

void Decor::update(float dt) {
  phase += 1.6f * dt;

  // Flankenerkennung: genau beim Übergang von "geschlossen" zu "offen" Blase auslösen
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
  outY = 157.0f;
  return true;
}

void Decor::drawFloorLine(TFT_eSprite &sprite, int offsetX) {
  uint16_t sandColor   = sprite.color565(0xB8, 0xA9, 0x82); // Warmes Sandbeige
  uint16_t pebbleColor = sprite.color565(0x8A, 0x7F, 0x66); // Dunkleres Steingrau
  uint16_t grassColor  = sprite.color565(0x70, 0xE0, 0x00); // Frisches Gelbgrün

  sprite.setFreeFont(&FreeSans9pt7b);
  sprite.setTextDatum(MC_DATUM);

  // Wiederkehrendes ASCII-Muster für den Meeresboden über die vollen 320 px
  const char* pattern[] = {"_", "_", ".", "_", ",", "o", "_", ".", "_", "~", "_", ","};
  const int patternLen = 12;

  int index = 0;
  for (int worldX = 5; worldX <= 315; worldX += 9) {
    int px = worldX + offsetX;
    // Nur Zeichen rendern, die in der aktuellen 160-px-Hälfte sichtbar sind
    if (px >= -12 && px <= 172) {
      const char* ch = pattern[index % patternLen];

      if (ch[0] == 'o') {
        sprite.setTextColor(pebbleColor);
        sprite.drawString(ch, px, 165);
      } else {
        sprite.setTextColor(sandColor);
        // '_' sitzt im Font etwas tiefer, '.' und ',' liegen direkt auf der Linie
        int py = (ch[0] == '_') ? 164 : 165;
        sprite.drawString(ch, px, py);
      }
    }
    index++;
  }

  // Kurze Grasbüschel an freien Stellen zwischen den großen Seegras-Halmen
  sprite.setTextColor(grassColor);
  const int tuftX[] = {48, 270};
  for (int i = 0; i < 2; i++) {
    int px = tuftX[i] + offsetX;
    if (px >= -12 && px <= 172) {
      sprite.drawString("w", px, 162);
    }
  }
}

void Decor::drawAnemone(TFT_eSprite &sprite, int x, int offsetX) {
  uint16_t baseColor = sprite.color565(0xD9, 0x4E, 0x8C);
  uint16_t tipColor  = sprite.color565(0xFF, 0xB3, 0xD9);

  sprite.setFreeFont(&FreeSans9pt7b);
  sprite.setTextDatum(MC_DATUM);

  // Fuß der Seeanemone
  sprite.setTextColor(baseColor);
  sprite.drawString("(_)", x + offsetX, 162);

  // 4 Tentakel fächern sich nach oben auf und wiegen in der Strömung
  const int spreadX[4] = {-11, -4, 4, 11};
  const int heightY[4] = {150, 146, 147, 151};
  const char* stems[4] = {"(", "(", ")", ")"};

  for (int i = 0; i < 4; i++) {
    int sway = (int)(sin(phase + i * 0.8f) * 2.0f);
    int tx = x + spreadX[i] + sway + offsetX;
    int ty = heightY[i];

    sprite.setTextColor(baseColor);
    sprite.drawString(stems[i], tx, ty);

    // Leuchtende Tentakelspitze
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
    sprite.drawString("(  )", x + offsetX, 162);
    sprite.setTextColor(pearlColor);
    sprite.drawString("o", x + offsetX, 162);
  } else {
    sprite.drawString("(__)", x + offsetX, 163);
  }
}

void Decor::drawCoral(TFT_eSprite &sprite, int x, int offsetX) {
  uint16_t coralColor = sprite.color565(0xB3, 0x88, 0xFF);

  sprite.setFreeFont(&FreeSans9pt7b);
  sprite.setTextColor(coralColor);
  sprite.setTextDatum(MC_DATUM);

  // Verzweigte Geweihkoralle
  sprite.drawString("|", x + offsetX, 160);
  sprite.drawString("Y", x + offsetX, 149);
  sprite.drawString("v", x - 6 + offsetX, 138);
  sprite.drawString("v", x + 6 + offsetX, 138);
}

void Decor::draw(TFT_eSprite &sprite, int offsetX) {
  drawFloorLine(sprite, offsetX);
  drawAnemone(sprite, 101, offsetX);
  drawClam(sprite, 159, offsetX);
  drawCoral(sprite, 216, offsetX);
  sprite.setTextDatum(TL_DATUM);
}