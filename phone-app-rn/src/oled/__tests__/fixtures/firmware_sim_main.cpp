// Renders the firmware's real screens for given states, for comparing with the app's
// TypeScript port. Usage: ./sim_rn <out-dir>
#include "ui.h"
#include "settings.h"
#include <Wire.h>
unsigned long g_millis = 0;
uint8_t g_frame[64][128];
TwoWire Wire; HWSerial Serial;
int g_battPct = 82; bool g_battUsb = false;
Settings settings = {200, 8, 5, 3, true, 2};
void settingsSave() {}
static const char *outDir;
static void save(const char *name) {
  char path[256]; snprintf(path, sizeof path, "%s/%s.pbm", outDir, name);
  FILE *f = fopen(path, "w"); fprintf(f, "P1\n128 64\n");
  for (int y = 0; y < 64; y++) { for (int x = 0; x < 128; x++) fputc(g_frame[y][x] ? '1' : '0', f); fputc('\n', f); }
  fclose(f);
}
int main(int argc, char **argv) {
  outDir = argc > 1 ? argv[1] : ".";
  uiBegin();
  AppState s; s.bleConnected = true; s.appLinked = true; s.hasTrack = true; s.playing = true;
  strcpy(s.title, "Kesariya (From Brahmastra) - a long title that scrolls");
  strcpy(s.artist, "Arijit Singh");
  strcpy(s.nextTitle, "Apna Bana Le");
  s.durationMs = 268000; s.progressMs = 61000;
  for (int i = 0; i < 128; i++) s.art[i] = (uint8_t)((i * 37) ^ (i >> 2) * 11);
  s.artValid = true;
  // a: playing with art, 1 s into the song (marquee still holding), art shown (not dancing)
  g_millis = 100000; s.trackVersion = 1; s.progressStamp = 100000;
  uiRender(SCR_NOW_PLAYING, s, true);   // registers the song, scrollStart = 100000
  g_millis = 101000; uiRender(SCR_NOW_PLAYING, s, true); save("a_now_art");
  // b: 4.2 s later: marquee scrolling
  g_millis = 104200; uiRender(SCR_NOW_PLAYING, s, true); save("b_now_scroll");
  // c: dance window (seconds 10..14 mod 15)
  g_millis = 116000; uiRender(SCR_NOW_PLAYING, s, true); save("c_now_dance");
  // d: paused, USB power, no art
  s.playing = false; s.artValid = false; g_battUsb = true;
  g_millis = 117000; uiRender(SCR_NOW_PLAYING, s, true); save("d_now_paused");
  g_battUsb = false;
  // e: ring
  uiRing(800); save("e_ring");
  return 0;
}
