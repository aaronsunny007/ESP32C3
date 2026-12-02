/*
 * touch_test - does the ESP32 actually SEE the touch pad?
 *
 * The LED on the TTP223 board lights from the module's own sensing. It lights
 * even if the I/O wire never reaches the ESP32, so it proves nothing about the
 * wiring. This sketch shows what GPIO3 reads, on the screen, in big letters.
 *
 * Upload: board "ESP32C3 Dev Module", USB CDC On Boot: Enabled.
 * Wiring: exactly the bench-test wiring. Nothing extra.
 *
 * 1.3" SH1106 screen (the one you have): leave the line below as it is.
 * 0.96" SSD1306 screen: change the 1 to a 0.
 */
#define USE_SH1106  1

#define TOUCH_PIN   3
#define OLED_SDA    8
#define OLED_SCL    9
#define OLED_ADDR   0x3C

#include <Wire.h>
#include <Adafruit_GFX.h>
#if USE_SH1106
#include <Adafruit_SH110X.h>
Adafruit_SH1106G display(128, 64, &Wire, -1, 400000UL, 400000UL);
#define COL_ON  SH110X_WHITE
#define COL_OFF SH110X_BLACK
#else
#include <Adafruit_SSD1306.h>
Adafruit_SSD1306 display(128, 64, &Wire, -1, 400000UL, 400000UL);
#define COL_ON  SSD1306_WHITE
#define COL_OFF SSD1306_BLACK
#endif

static uint32_t rises = 0;             // how many times the pin went low -> high
static bool last = false;
static unsigned long highSince = 0;    // when the pin last went high
static unsigned long everHigh = 0;     // has the pin EVER been high?

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT_PULLDOWN);
  Wire.begin(OLED_SDA, OLED_SCL);
#if USE_SH1106
  bool ok = display.begin(OLED_ADDR, true);
#else
  bool ok = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
#endif
  if (!ok) { Serial.println("No screen at 0x3C"); while (1) delay(500); }
  display.setTextColor(COL_ON);
  display.setTextWrap(false);
}

void loop() {
  bool now = digitalRead(TOUCH_PIN) == HIGH;
  unsigned long ms = millis();
  if (now && !last) { rises++; highSince = ms; everHigh = ms; }
  last = now;

  display.clearDisplay();

  // Big verdict: does GPIO3 read high right now?
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print(now ? "TOUCH YES" : "TOUCH no");

  display.setTextSize(1);
  display.setCursor(0, 22);
  display.print("GPIO3 reads: ");
  display.print(now ? "HIGH" : "LOW");

  display.setCursor(0, 32);
  display.print("rising edges: ");
  display.print(rises);

  // What it means, in words, on the screen.
  display.setCursor(0, 46);
  if (!everHigh) {
    display.print("Never high yet.");
    display.setCursor(0, 56);
    display.print("Signal wire not in GPIO3?");
  } else if (now && ms - highSince > 3000) {
    display.print("Stuck HIGH 3s+ = latched.");
    display.setCursor(0, 56);
    display.print("A/B pad bridged? (toggle)");
  } else {
    display.print("Pin is moving. Good.");
    display.setCursor(0, 56);
    display.print("Tap: count must go up.");
  }
  display.display();

  Serial.printf("GPIO3=%d rises=%lu\n", now ? 1 : 0, rises);
  delay(60);
}
