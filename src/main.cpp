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

void setup() {
  // Switch Display Power: ON
  pinMode(15, OUTPUT);
  digitalWrite(15, HIGH);

  // Start display and rotate sideways
  tft.init();
  tft.setRotation(1);

  // Fill screen black and draw fish
  img.createSprite(320, 170);

  img.fillScreen(TFT_BLACK);
  img.setTextSize(2);
  img.setTextColor(TFT_CYAN, TFT_BLACK);
  img.drawString("><(((o>", 50, 75);
}

void loop() {
  // put your main code here, to run repeatedly:
}

// put function definitions here:
