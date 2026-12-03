#include <Arduino.h>
#include <TFT_eSPI.h>

// Creating new TFT_eSPI object
TFT_eSPI tft = TFT_eSPI();

void setup() {
  // Switch Display Power: ON
  pinMode(15, OUTPUT);
  digitalWrite(15, HIGH);

  // Start display and rotate sideways
  tft.init();
  tft.setRotation(1);

  // Fill screen black and draw fish
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.drawString("><(((o>", 50, 75);
}

void loop() {
  // put your main code here, to run repeatedly:
}

// put function definitions here:
