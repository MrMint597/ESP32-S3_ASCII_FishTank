#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>

// Futterteilchen als ASCII-Zeichen ('.', 'o', '*', '+')
struct Food {
  float x;
  float y;
  float speed;
  uint8_t type;
  bool active;
};

class Fish {
public:
  float x;
  float y;
  int dir;                 // 1 = rechts, -1 = links
  float speed;             // Normale Schwimmgeschwindigkeit in px/s
  float baseY;             // Mittlere Schwimmtiefe
  uint16_t charColors[7];  // Eigene Farbe für jedes der 7 ASCII-Zeichen
  bool small;              // true = kleine Variante (FreeSans9pt7b)
  bool isClownfish;        // true = schwimmt gelegentlich in der Seeanemone
  String name;

  // Konstruktor 1: Einfarbiger Fisch
  Fish(float startX, float startY, float swimSpeed, uint16_t fishColor, bool isSmall = false, String name = "Helene Fisch");

  // Konstruktor 2: Gestreifter Fisch (Clownfisch)
  Fish(float startX, float startY, float swimSpeed, uint16_t mainColor, uint16_t stripeColor, bool isSmall = false, String name = "matjes");

  void update(float dt, Food pellets[], int maxFood, uint16_t claimedMask = 0, bool isNightMode = false);
  void draw(TFT_eSprite &sprite, int offsetX);
  void startle(float shelterX);

  float getMouthX() const;
  int getTargetFood() const { return targetFood; }
  bool isOverfed() const { return overfedTimer > 0.0f; }
  bool isStartled() const { return startleTimer > 0.0f; }

private:
  float width;             // Gesamtbreite in Pixeln (62 px normal, 46 px klein)
  float wigglePhase;
  float depthPhase;
  int targetFood;          // Index des anvisierten Futterkorns (-1 = keins)
  float eatTimer;          // Countdown für die Kau-Animation
  bool mouthOpen;          // Aktueller Maulzustand (< oder >)

  // Sättigung & Fresskoma
  int eatenCount;
  int maxCapacity;
  float digestTimer;
  float overfedTimer;

  // Erschrecken (Ans Glas klopfen)
  float startleTimer;
  float shelterTargetX;

  // Anemonen-Kontakt (nur Clownfisch)
  float anemoneTimer;
  float anemoneCooldown;
  float anemonePhase;

  int getCharY(int currentBaseY, float phase, int index, int direction);
};