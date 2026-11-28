// NomadSetupScreen.h - what Nomad's screen shows while it is being set up (plan 6.1 §4.5).
//
// Two layouts, on LVGL's top layer, above the status pages, so first-run indexing doesn't hide
// them:
//   - the join strip: "WiFi <name>" / "Password <password>" at the bottom of the screen, while
//     nobody has set an admin password yet or the owner hasn't seen the password Nomad picked
//   - the code page (whole screen): the 8-digit code a phone types to set the first admin
//     password ("Admin setup"), or to reset a forgotten one ("Admin reset"), with the WiFi
//     details under it
// Made on demand and deleted when hidden, so it costs nothing at other times.
//
// No Arduino or ESP-IDF here, only LVGL, so tools/screen/preview can draw it on a PC. Every
// call has to come from the task that owns LVGL (or hold the sketch's LvglLock).
#pragma once
#include <stdint.h>
#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  uint8_t full;          // 1: the code page (whole screen), 0: the join strip (bottom)
  char title[28];        // "Admin setup" / "Admin reset"
  char code[12];         // "4829 1375"
  char k1[12], v1[40];   // "WiFi", the hotspot name        | WiFi Mode: "Open", "on your phone"
  char k2[12], v2[64];   // "Password", the password         | WiFi Mode: "", "http://<ip>/setup"
  char foot[32];         // "Works for 10 minutes"
} SetupScreenMsg;

void setupScreenShow(const SetupScreenMsg *m);
void setupScreenHide(void);
int setupScreenShown(void);   // 0 none, 1 strip, 2 code page
int setupScreenStripTop(void);   // the strip's top y, or 0 when the strip isn't showing (NomadMain.h, mainSetStrip)

#ifdef __cplusplus
}
#endif
