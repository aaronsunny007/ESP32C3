// touch_test_serial - bench diagnostic for the TTP223 touch pad on the ESP32-C3 SuperMini.
//
// Does three things at once, so it works even if the serial monitor is unreliable:
//   1. The onboard LED (GPIO 8) mirrors the touch pad. Touch -> LED flips.
//   2. Prints a line every 500 ms whether or not anything changed, so silence
//      on the monitor means "not running", never "nothing to report".
//   3. Scans the other candidate GPIOs, so if the SIG wire is in the wrong hole
//      it still tells you which pin it actually landed on.
//
// Expected with a correctly wired TTP223 in its default mode (A and B pads open):
//   finger off -> TOUCH(GPIO3)=low      finger on -> TOUCH(GPIO3)=HIGH
//
// Upload settings: ESP32C3 Dev Module, USB CDC On Boot = Enabled, 115200 baud.
//
// GPIO 8 is also the OLED's SDA line. This sketch never starts I2C, so the panel
// just stays dark while the test runs. Flash bag_clip again afterwards.

const int TOUCH_PIN = 3;    // same as TOUCH_PIN in firmware/bag_clip/config.h
const int LED_PIN   = 8;    // SuperMini onboard LED

// Other pins worth watching, in case the SIG wire is not in the GPIO 3 hole.
// 8 and 9 are left out on purpose: the OLED sits on them and its pull-ups
// would read HIGH all the time. 18/19 are USB, 20/21 are the UART.
const int SCAN[] = {0, 1, 2, 4, 5, 6, 7, 10};
const int SCAN_N = sizeof(SCAN) / sizeof(SCAN[0]);

unsigned long lastPrint = 0;
int   lastTouch = -1;
long  taps      = 0;

void setup() {
  Serial.begin(115200);
  delay(1500);

  pinMode(TOUCH_PIN, INPUT_PULLDOWN);
  pinMode(LED_PIN, OUTPUT);
  for (int i = 0; i < SCAN_N; i++) pinMode(SCAN[i], INPUT_PULLDOWN);

  Serial.println();
  Serial.println("=== touch_test ===");
  Serial.println("TOUCH_PIN = GPIO 3. Onboard LED mirrors it.");
  Serial.println("Hold a finger on the pad for ~2s, then let go. Repeat a few times.");
  Serial.println();
}

void loop() {
  int touch = digitalRead(TOUCH_PIN);

  // 1. LED follows the pad. Whatever the LED does at rest, it must do the
  //    opposite while your finger is down - the polarity itself does not matter.
  digitalWrite(LED_PIN, touch);

  // 2. Count rising edges, the same event the real firmware triggers on.
  if (touch == HIGH && lastTouch == LOW) {
    taps++;
    Serial.print(">>> TOUCH DETECTED  (tap #");
    Serial.print(taps);
    Serial.println(")");
  }
  if (touch == LOW && lastTouch == HIGH) {
    Serial.println("<<< released");
  }
  lastTouch = touch;

  // 3. Heartbeat twice a second, always, changed or not.
  if (millis() - lastPrint >= 500) {
    lastPrint = millis();

    Serial.print(millis() / 1000.0, 1);
    Serial.print("s  TOUCH(GPIO3)=");
    Serial.print(touch ? "HIGH" : "low ");
    Serial.print("   taps=");
    Serial.print(taps);

    Serial.print("   other pins HIGH: ");
    bool any = false;
    for (int i = 0; i < SCAN_N; i++) {
      if (digitalRead(SCAN[i])) {
        Serial.print("GPIO");
        Serial.print(SCAN[i]);
        Serial.print(" ");
        any = true;
      }
    }
    if (!any) Serial.print("(none)");
    Serial.println();
  }

  delay(10);
}
