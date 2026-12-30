// Firmware update over Bluetooth. The Bag Clip app sends a new firmware image in small pieces
// through the OTA characteristic (see PROJECT.md "Firmware update over Bluetooth"). Only a
// PIN-paired phone can write it, because the characteristic needs an encrypted, authenticated link.
// The image is checked (ESP32-C3 header, length, CRC-32) before the clip reboots into it.
#pragma once
#include <Arduino.h>

// Bluetooth task: the phone wrote the OTA characteristic. Only quick work happens here;
// the flash erase and the final check run in otaUpdate().
void otaCommand(const uint8_t *data, size_t len);

// Main loop: does the slow flash work (erase, finish) and reboots after a successful update.
void otaUpdate();

// True while an update is running. The clip must stay awake and connected then.
bool otaBusy();

// The phone disconnected: an update in progress is abandoned (the old firmware stays).
void otaConnectionLost();

// What the phone reads from the OTA status characteristic: "idle", "erasing", "ready",
// "receiving 123456", "checking", "done", or "err <reason>".
String otaStatusText();

// The text that identifies this build (also in the .bin file). The phone looks for it
// before sending: "BAGCLIP-OTA fw=3.5.0 oled=ssd1306".
const char *otaMarker();
