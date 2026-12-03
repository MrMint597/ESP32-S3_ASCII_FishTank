#include <Arduino.h>
#include <TFT_eSPI.h>

// Creating new TFT_eSPI object
TFT_eSPI tft = TFT_eSPI();

// To prevend flickering of the display 
TFT_eSprite img = TFT_eSprite(&tft);

// Initializing variables for movement of the fish
int fishX = 20;
int fishY = 75;
int dir = 1;                        // Direction for the fish -> 1= to the right; -1= to the left
unsigned long lastFrame = 0;        // Saves time of the last frame

// Bubbles
int bubbleX = 115;
int bubbleY = 75;

void setup() {
  // Switch Display Power: ON
  pinMode(15, OUTPUT);
  digitalWrite(15, HIGH);

  // Start display and rotate sideways
  tft.init();
  tft.setRotation(3);

  // Changed to 8-Color-Depth
  img.setColorDepth(8);

  // Fill screen black and draw fish
  img.createSprite(320, 170);
}

void loop() {
  if (millis() - lastFrame < 50){
    return;
  }
  lastFrame = millis();

  fishX += dir * 3;

  if (fishX > 220){
    dir = -1;
  }
  if (fishX < 10){
    dir = 1;
  }

  int waveY = fishY + ((fishX / 12) % 3) - 1;

  bubbleY -= 3;
  if (bubbleY < 26) {
    bubbleY = waveY;
    bubbleX = (dir == 1) ? (fishX + 95) : (fishX - 10);
  }
  img.fillScreen(TFT_BLACK);
  img.setTextSize(2);

  img.setTextColor(TFT_BLUE, TFT_BLACK);
  img.drawString("~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~", 8, 6, 2);

  img.setTextColor(TFT_CYAN, TFT_BLACK);
  img.drawString(dir == 1 ? "><(((o>" : "<o)))><", fishX, waveY, 4);

  img.setTextColor(TFT_WHITE, TFT_BLACK);
  img.drawString((bubbleY % 6 == 0) ? "o" : ".", bubbleX, bubbleY, 2);

  bool sway = (millis() / 500) % 2 == 0;
  int weedX[] = {25, 110, 195, 275};
  img.setTextColor(TFT_GREEN, TFT_BLACK);
  for (int i = 0; i < 4; i++) {
    img.drawString(sway ? "(" : ")", weedX[i], 134, 2);
    img.drawString(sway ? ")" : "(", weedX[i], 150, 2);
  }

  img.pushSprite(0, 0);

  // put your main code here, to run repeatedly:
}

// put function definitions here:
