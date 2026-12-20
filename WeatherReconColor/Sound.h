#pragma once
// =====================================================================
//  Sound.h  -  BEEPS on a buzzer (optional, OFF to start)
//  Wiring: buzzer +  -> D0      buzzer -  -> GND
//  A small 3.3 V passive piezo works best; an active buzzer works too.
//  No buzzer wired = nothing happens. Turn it on: Settings > Sound (tap).
//  Beeps only when something CHANGES, never on every update, never on taps.
//  Quiet 2200-0700, except tornado-level alerts.
//  Weather Recon Color v1.0  -  by Squirrel Hunter XP
// =====================================================================

#define BUZZER_PIN D0          // GPIO16: no hardware PWM, so the tone is made by hand
bool quietHours();             // in the .ino

// square wave on D0 for ms milliseconds (works for passive and active buzzers)
void tone16(int hz, int ms) {
  if (hz <= 0) { delay(ms); return; }
  uint32_t half = 500000UL / hz, end = millis() + ms, last = millis();
  while ((int32_t)(millis() - end) < 0) {
    digitalWrite(BUZZER_PIN, HIGH); delayMicroseconds(half);
    digitalWrite(BUZZER_PIN, LOW);  delayMicroseconds(half);
    if (millis() - last > 20) { last = millis(); yield(); }   // keep Wi-Fi happy
  }
  digitalWrite(BUZZER_PIN, LOW);
}

enum { SND_TORNADO, SND_WARNING, SND_WATCH, SND_GUSTS, SND_RAIN, SND_WIFI_LOST, SND_SAVED, SND_FAIL, SND_TEST };
static const char* const SND_NAME[] = { "tornado siren", "warning", "watch", "gusts over limit", "rain soon",
                                        "Wi-Fi lost", "setup saved", "setup failed", "test" };

// force = play even in quiet hours (tornado) or when sound is OFF (test)
void playSound(int s, bool force = false) {
  if (demoOn) return;
  if (!force && !cfg.sound) return;
  if (s != SND_TORNADO && s != SND_TEST && quietHours()) { repf("Sound: %s skipped (quiet hours)", SND_NAME[s]); return; }
  if (s == SND_TORNADO && !cfg.sound) return;          // OFF means off, even for this
  repf("Sound: %s", SND_NAME[s]);
  switch (s) {
    case SND_TORNADO:                                  // siren: up and down, 3 times
      for (int r = 0; r < 3; r++) {
        for (int f = 600; f <= 1400; f += 50) tone16(f, 18);
        for (int f = 1400; f >= 600; f -= 50) tone16(f, 18);
      }
      break;
    case SND_WARNING: for (int i = 0; i < 3; i++) { tone16(1000, 450); delay(200); } break;
    case SND_WATCH:   for (int i = 0; i < 2; i++) { tone16(880, 300); delay(200); } break;
    case SND_GUSTS:   tone16(330, 500); break;
    case SND_RAIN:    tone16(1760, 90); delay(90); tone16(1760, 90); break;
    case SND_WIFI_LOST: tone16(262, 400); break;
    case SND_SAVED:   tone16(1047, 90); tone16(1319, 90); tone16(1568, 160); break;
    case SND_FAIL:    tone16(196, 600); break;
    case SND_TEST:    tone16(1047, 120); delay(60); tone16(1568, 160); break;
  }
}

// called after each update: beep for things that just changed
void soundAfterUpdate() {
  static bool first = true;
  static int lastLevel = 0; static char lastName[48] = "";
  static bool wasGusty = false, wasRainy = false;
  bool gusty = wx.ok && birdGust() >= cfg.gust;
  const char* ov = wx.ok ? barOverride() : nullptr;
  bool rainy = ov && (!strcmp(ov, "rain soon") || !strcmp(ov, "snow soon"));
  if (!first) {
    bool newAlert = al.ok && al.level >= 2 && (al.level > lastLevel || strcmp(al.name, lastName) != 0);
    if (newAlert) playSound(al.level >= 4 ? SND_TORNADO : al.level == 3 ? SND_WARNING : SND_WATCH);
    else if (gusty && !wasGusty) playSound(SND_GUSTS);
    else if (rainy && !wasRainy) playSound(SND_RAIN);
  }
  first = false;
  if (al.ok) { lastLevel = al.level; strlcpy(lastName, al.name, sizeof(lastName)); }
  wasGusty = gusty; wasRainy = rainy;
}
