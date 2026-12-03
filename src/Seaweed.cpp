#include "Seaweed.h"

Seaweed::Seaweed() {
  currentPhase = 0.0f;
}

void Seaweed::update(float dt) {
  currentPhase += 1.3f * dt;
}

void Seaweed::draw(TFT_eSprite &sprite, int offsetX) {
  sprite.setFreeFont(&FreeSans9pt7b);
  sprite.setTextColor(TFT_GREEN);
  sprite.setTextDatum(MC_DATUM);

  for (int i = 0; i < 6; i++) {
    float stalkPhase = currentPhase - baseX[i] * 0.025f;

    for (int s = 0; s < segments[i]; s++) {
      float wave = sin(stalkPhase - s * 0.65f) * 0.75f +
                   sin(stalkPhase * 0.45f - s * 0.35f) * 0.25f;

      float swayX = wave * (1.2f + s * 1.6f);

      const char* ch = (s % 2 == 0) ? "(" : ")";
      float alignX = (s % 2 == 0) ? -1.0f : 1.0f;

      int charX = (int)(baseX[i] + swayX + alignX) + offsetX;
      int charY = 161 - s * 12;

      sprite.drawString(ch, charX, charY);
    }
  }

  sprite.setTextDatum(TL_DATUM);
}