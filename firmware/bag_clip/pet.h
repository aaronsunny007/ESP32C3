// The panda's life: the clock (set by the phone app), moods by time of day, feeding once
// a day (menu -> Feed panda) and petting (one tap on the idle panda). The pictures are in
// mood_img.h; ui.cpp decides which one shows. Times of day are in config.h.
#pragma once
#include <Arduino.h>

// The clock. The app sends the phone's local time with every update; the ESP32 keeps
// counting through deep sleep, and loses it only when switched off (until the phone
// connects again).
void clockSet(uint32_t localSecs);   // seconds since 1970 in the phone's time zone
bool clockValid();
int  clockHour();                    // 0-23, -1 when the time is unknown
int  clockMinute();

enum Mood : uint8_t { MOOD_NORMAL, MOOD_MORNING, MOOD_LUNCH, MOOD_NIGHT };
Mood moodNow();                      // MOOD_NORMAL when the time is unknown

// Feeding. Kept in flash, so it survives sleep and switching off.
// The panda's hat by time of day, season and week (config.h, table in pet.cpp). 0 = none,
// else an OUTFIT_ number (outfit_ids.h); the picture is hat number - 1 in outfit_img.h.
// Separate from the earned Outfit below: this one is the seasonal headwear.
uint8_t hatNow();

enum FeedResult : uint8_t { FEED_YUM, FEED_FULL, FEED_NO_CLOCK };
void       petBegin();
FeedResult petFeed();                // FEED_FULL: already fed today
bool       petHungry();              // not fed today, from HUNGRY_FROM_HOUR
uint16_t   petStreak();              // days in a row it has been fed

// Petting.
void          petPat();
unsigned long petPatAt();            // millis() of the last pat, 0 = never

// Outfits: the panda earns something to wear as your streaks grow (the longest of the
// feeding streak and the habit streaks). Drawn over the panda in ui.cpp (drawOutfit).
enum Outfit : uint8_t { OUTFIT_NONE, OUTFIT_BOW, OUTFIT_CAP, OUTFIT_SCARF, OUTFIT_CROWN, OUTFIT_COUNT };
Outfit      outfitNow();
uint16_t    outfitStreak();          // the streak the outfit comes from, in days
uint16_t    outfitDaysFor(Outfit o); // days in a row needed for that outfit
const char *outfitName(Outfit o);
