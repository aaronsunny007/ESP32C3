// Smallest possible check that the 1.3" SH1106 screen is alive.
// Nothing else from the project is involved: no Bluetooth, no menus, no panda.
//
// Board: ESP32C3 Dev Module, USB CDC On Boot: Enabled, 115200 baud.
// Wiring is the same as the bench test: VCC->3V3, GND->G, SDA->GPIO 8, SCK/SCL->GPIO 9.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#define SDA_PIN 8
#define SCL_PIN 9

Adafruit_SH1106G display(128, 64, &Wire, -1);

void setup() {
  Serial.begin(115200);
  delay(400);                      // let USB CDC come up before we print
  Serial.println();
  Serial.println("--- OLED test ---");

  Wire.begin(SDA_PIN, SCL_PIN);

  // 1. Who is on the bus?
  int found = 0;
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("I2C device at 0x%02X\n", addr);
      found++;
    }
  }
  if (found == 0) {
    Serial.println("NOTHING on the bus -> SDA/SCL/GND wiring, or the screen has no power");
  }

  // 2. Can we drive it?
  if (!display.begin(0x3C, true)) {
    Serial.println("begin() failed at 0x3C");
    return;
  }
  Serial.println("begin() ok, drawing...");

  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, 0);
  display.println("HELLO");
  display.setTextSize(1);
  display.println("screen is alive");
  display.drawRect(0, 0, 128, 64, SH110X_WHITE);   // border: shows the full panel
  display.display();

  Serial.println("drawn. If the screen is still dark, it is power or the panel itself.");
}

void loop() {}
