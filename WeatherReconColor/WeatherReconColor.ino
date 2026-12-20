// =====================================================================
//  WeatherReconColor.ino  -  Weather Recon Color v1.0
//  by Squirrel Hunter XP
//
//  A color weather station for the ThingPulse ESP8266 WiFi Color Display
//  Kit 2.4" (Wemos D1 mini or D1 mini Pro + ILI9341 touch screen).
//  Arduino board setting: LOLIN(WEMOS) D1 R2 & mini, or LOLIN(WEMOS) D1 mini Pro
//  Libraries: Adafruit GFX, Adafruit ILI9341, XPT2046_Touchscreen, ArduinoJson (v7)
//
//  FIRST START: the demo plays. Tap the screen to set it up: touch setup
//  (4 crosses), then the setup screen with 2 QR codes. Your phone joins
//  the board's Wi-Fi "WeatherRecon-Setup" and you type your Wi-Fi and town.
//  Nothing personal is typed into this code. See docs/USER-GUIDE.md.
//
//  Pages (tap anywhere = next page, tap the bottom strip = update now,
//  back to Main after 30 s):
//   1 MAIN      live sky + big temperature, the bird bar, conditions,
//               wind, alerts, rain/snow countdown, tomorrow, holidays (US)
//   2 FORECAST  3 or 5 days (pick in setup, or tap the row on Settings)
//   3 ALERTS    US weather alerts (National Weather Service)
//   4 12 HOURS  temperature line + rain/snow chance bars
//   5 WIND      wind now, direction, gust chart with your gust limit
//   6 SUN&MOON  sunrise, sunset, daylight, moon phase, next full moon
//   7 OUTSIDE   today, tomorrow and 5 days for the activity picked in setup
//   8 SETTINGS  what's saved, WI-FI / TOWN, FIX TOUCH, RESET
//  USB Serial Monitor: "town <name or ZIP>" changes the town (Wi-Fi must be set).
//  Optional buzzer: + to D0, - to GND. Settings > Sound turns beeps on (Sound.h).
//  Hold the bird bar 3 s = DEMO REEL. Hold the bottom strip 3 s = clear the
//  restart count. Weather: Open-Meteo (CC BY 4.0). Alerts: NWS.
// =====================================================================

#include <SPI.h>
#include <EEPROM.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>
#include <WiFiClientSecureBearSSL.h>
#include <ArduinoJson.h>
#include <time.h>
#include <math.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <XPT2046_Touchscreen.h>
#include <stdarg.h>

#include "Config.h"

Adafruit_ILI9341 tft(TFT_CS, TFT_DC);
XPT2046_Touchscreen ts(TOUCH_CS);

#include "Report.h"
#include "Restart.h"
#include "Screen.h"
#include "Touch.h"
#include "Settings.h"
#include "Net.h"
#include "Demo.h"
#include "Calc.h"
#include "Sky.h"
#include "Pages.h"
#include "Pages2.h"
#include "Sound.h"
#include "QRCodes.h"
#include "Setup.h"

uint32_t lastTouchMs = 0;
time_t nextDue = 0;                    // next quarter-hour update
uint32_t lastUpdMs = 0;
char lastAlertKey[56] = "";
uint32_t flashUntil = 0, flashTick = 0;

time_t nextQuarter(time_t now) {
  struct tm t = *localtime(&now);
  t.tm_sec = 0;
  t.tm_min = (t.tm_min / UPDATE_EVERY_MIN + 1) * UPDATE_EVERY_MIN;
  return mktime(&t);
}

bool quietHours() {
  if (!timeOk()) return false;
  time_t n = time(nullptr); int h = localtime(&n)->tm_hour;
  return h >= QUIET_START || h < QUIET_END;
}

void doUpdate() {
  if (!cfg.ok) return;                          // not set up yet: the demo plays
  if (demoOn) { updPending = true; return; }    // runs right after the demo reel
  updating = true; drawBar();
  if (WiFi.status() != WL_CONNECTED) wifiStart();
  bool w = false, a = false, d = false;
  if (WiFi.status() == WL_CONNECTED) {
    offlineSince = 0;
    w = getWeather();
    a = getAlerts();
    d = getDrum();
  }
  updating = false;
  lastUpdMs = millis();
  repf("UPDATE: weather %s, alerts %s, Fort Drum %s, free RAM %u",
       w ? "ok" : "FAIL", a ? "ok" : "FAIL", d ? "ok" : "FAIL", ESP.getFreeHeap());
  // a NEW big alert: flash + jump to ALERTS (quiet hours: tornado-level only)
  char key[56]; snprintf(key, sizeof(key), "%d %s", al.level, al.name);
  if (al.major && al.level >= 2 && strcmp(key, lastAlertKey) != 0) {
    if (!quietHours() || al.level >= 4) {
      page = PG_ALERTS;
      flashUntil = millis() + FLASH_S * 1000UL;
      rep("NEW BIG ALERT: flashing");
    }
  }
  strlcpy(lastAlertKey, key, sizeof(lastAlertKey));
  drawPage();
  if (w || a) soundAfterUpdate();               // beeps for what changed (Sound.h)
}

// ---------------- demo reel ----------------
uint32_t demoNext = 0, demoBlink = 0;
bool demoLit = true;
void demoShow() {
  digitalWrite(TFT_LED, HIGH);
  demoScene(demoStep);
  page = DEMO_PAGE[demoStep];
  repf("DEMO scene %d/%d: %s", demoStep + 1, DEMO_SCENES, DEMO_NAME[demoStep]);
  drawPage();
  demoNext = millis() + DEMO_STEP_MS;
}
void demoStart() {
  if (demoOn || (cfg.ok && !wx.ok)) return;
  flashUntil = 0;
  wxNew = wx; alSave = al; drSave = dr;            // keep the real weather
  demoOn = true; demoStep = 0; updPending = false;
  rep("DEMO reel start");
  demoShow();
}
void demoEnd() {
  if (!demoOn) return;
  wx = wxNew; al = alSave; dr = drSave;            // real weather back
  demoOn = false; page = 0; lastTouchMs = 0;
  digitalWrite(TFT_LED, HIGH);
  rep("DEMO reel end, back to live weather");
  if (updPending) { updPending = false; doUpdate(); } else drawPage();
}
void demoNextScene() {
  if (++demoStep >= DEMO_SCENES) {
    if (!cfg.ok) { demoStep = 0; demoShow(); }  // not set up yet: play it again
    else demoEnd();
  } else demoShow();
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  pinMode(TFT_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT); digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(TFT_LED, HIGH);
  EEPROM.begin(EEPROM_BYTES);
  tft.begin();
  tft.setRotation(SCREEN_ROTATION);
  ts.begin();
  reportBoard();
  rstBoot();
  loadCal();
  loadCfg();

  tft.fillScreen(C_BLACK);
  headerBar("WEATHER RECON");
  centerText("COLOR", 60, 3, C_YELLOW, C_BLACK);
  centerText("v" TEST_VERSION, 96, 2, C_GRAY, C_BLACK);
  centerText("by Squirrel Hunter XP", 130, 1, C_WHITE, C_BLACK);

  if (!cfg.ok) {                                // never set up: play the demo until a tap
    rep("Not set up yet: demo reel until a tap");
    centerText("Not set up yet", 180, 2, C_WHITE, C_BLACK);
    delay(2000);
    demoStart();
    return;
  }
  if (!calOk) runTouchSetup();                  // set up before, touch lost: do it again
  repf("Town: %s, %s (%s)  %s", cfg.town, cfg.state, cfg.cc, cfg.tzName);
  buildUrls();
  setenv("TZ", cfg.tz, 1); tzset();
  centerText("Joining Wi-Fi...", 170, 1, C_WHITE, C_BLACK);
  centerText(cfg.ssid, 186, 1, C_WHITE, C_BLACK);
  bool ok = wifiStart();
  if (ok) {
    configTime(cfg.tz, "pool.ntp.org", "time.nist.gov");
    uint32_t t0 = millis();
    while (!timeOk() && millis() - t0 < 15000) delay(200);
  } else offlineSince = millis();
  rstStamp();
  doUpdate();
  nextDue = timeOk() ? nextQuarter(time(nullptr)) : 0;
}

void loop() {
  uint32_t ms = millis();

  serialCmd();                                  // USB: "town <name>" (Setup.h)

  // ---- not set up yet: the demo loops, any tap starts setup ----
  if (!cfg.ok) {
    if (demoOn && (int32_t)(ms - demoNext) >= 0) demoNextScene();
    int x, y;
    if (readTap(x, y)) {
      rep("Tap: start setup");
      demoOn = false;
      if (!calOk) runTouchSetup();
      runSetup();                               // ends with a restart
    }
    delay(15);
    return;
  }

  // ---- Wi-Fi watch: NO WI-FI + time offline on the bottom bar ----
  bool on = WiFi.status() == WL_CONNECTED;
  if (!on && !offlineSince) { offlineSince = ms; rep("Wi-Fi lost"); drawBar(); playSound(SND_WIFI_LOST); }
  if (on && offlineSince) { offlineSince = 0; rep("Wi-Fi back"); doUpdate(); }
  if (rstStampDue && timeOk()) { rstStamp(); if (!demoOn) drawBar(); }
  static uint32_t lastBarMin = 0;
  if (offlineSince && !demoOn && ms - lastBarMin > 60000) { lastBarMin = ms; drawBar(); }

  // ---- quarter-hour updates ----
  if (timeOk()) {
    if (!nextDue) nextDue = nextQuarter(time(nullptr));
    if (time(nullptr) >= nextDue) { nextDue = nextQuarter(time(nullptr)); doUpdate(); }
  } else if (ms - lastUpdMs > UPDATE_EVERY_MIN * 60000UL) doUpdate();

  // ---- demo reel: next scene every 5 s; HIGH WIND scene flashes ----
  if (demoOn) {
    if ((int32_t)(ms - demoNext) >= 0) demoNextScene();
    else if (demoStep == 3 && ms - demoBlink >= 500) {
      demoBlink = ms; demoLit = !demoLit;
      drawAlertBox(demoLit);
      digitalWrite(TFT_LED, demoLit ? HIGH : LOW);
    }
  }

  // ---- alert flash (red warning / yellow watch), touch stops it ----
  if (flashUntil) {
    if ((int32_t)(ms - flashUntil) >= 0) { flashUntil = 0; digitalWrite(TFT_LED, HIGH); drawPage(); }
    else if (ms - flashTick >= 500) {
      flashTick = ms; flashOn = !flashOn;
      if (page != PG_ALERTS) { page = PG_ALERTS; drawPage(); }
      drawAlertBox(flashOn);
      digitalWrite(TFT_LED, flashOn ? HIGH : LOW);   // backlight blinks too
    }
  }

  // ---- touch: quick tap. bottom bar = update now, anywhere else = next page ----
  static bool wasDown = false;
  static uint32_t downAt = 0;
  static TS_Point lastP;
  static bool held = false;             // a 3 s hold already did its job
  bool down = isTouched();
  if (down && !wasDown) { downAt = ms; held = false; }
  if (down) lastP = ts.getPoint();      // remember where the finger is (lost on release)
  if (down && !held && ms - downAt >= HOLD_START_MS) {   // ---- 3 s hold ----
    held = true; lastTouchMs = ms;
    int x = 0, y = 0;
    if (demoOn) demoEnd();                         // during the reel: hold anywhere = quit
    else if (calOk && toScreen(lastP.x, lastP.y, x, y)) {
      if (y >= BAR_Y - 10) { rstClear(); drawBar(); }
      else if (page == 0 && y >= TBAR_Y - 30 && y <= TBAR_Y + TBAR_H + 20) demoStart();
    }
  }
  if (!down && wasDown && held) { /* hold finished, no tap */ }
  else if (!down && wasDown && ms - downAt > 40) {      // a real tap, on release
    lastTouchMs = ms;
    if (demoOn) { rep("DEMO tap: next scene"); demoNextScene(); }
    else if (flashUntil) { flashUntil = 0; digitalWrite(TFT_LED, HIGH); rep("Flash stopped by touch"); drawPage(); }
    else {
      int x = 0, y = 0;
      bool bar = false;
      if (calOk && toScreen(lastP.x, lastP.y, x, y)) bar = y >= BAR_Y - 10;
      if (bar) { rep("Tap: update now"); doUpdate(); }
      else if (page == PG_SETTINGS && calOk && inBtn(B_SETUP, x, y)) { rep("Settings: Wi-Fi / town"); runSetup(); }
      else if (page == PG_SETTINGS && calOk && inBtn(B_TOUCH, x, y)) { rep("Settings: fix touch"); runTouchSetup(); drawPage(); }
      else if (page == PG_SETTINGS && calOk && inBtn(B_SOUND, x, y)) { cfg.sound = !cfg.sound; saveCfg(); repf("Settings: sound %s", cfg.sound ? "ON" : "OFF"); drawPage(); if (cfg.sound) playSound(SND_TEST, true); }
      else if (page == PG_SETTINGS && calOk && inBtn(B_DAYS, x, y)) { cfg.days = cfg.days == 3 ? 5 : 3; saveCfg(); repf("Settings: forecast %d days", cfg.days); drawPage(); }
      else if (page == PG_SETTINGS && calOk && inBtn(B_RESET, x, y)) { rep("Settings: reset?"); confirmReset(); lastTouchMs = millis(); drawPage(); }
      else { page = (page + 1) % PAGES; repf("Tap: page %d", page + 1); drawPage(); }
    }
  }
  wasDown = down;

  // ---- 42-45 F = flashing yellow bar (errands only) ----
  static uint32_t lastBlink = 0; static bool blinkOn = true;
  if (page == 0 && wx.ok && !updating && !demoOn && barNeedsBlink() && ms - lastBlink >= 700) {
    lastBlink = ms; blinkOn = !blinkOn; drawTempBar(blinkOn);
  }

  // ---- back to Main after 30 s ----
  if (page != 0 && !demoOn && !flashUntil && lastTouchMs && ms - lastTouchMs > PAGE_BACK_S * 1000UL) {
    page = 0; lastTouchMs = 0; drawPage();
  }
  delay(15);
}
