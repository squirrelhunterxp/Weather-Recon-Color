#pragma once
// =====================================================================
//  Demo.h  -  DEMO REEL
//  Hold the colored bar 3 s = start. Plays by itself, 5 s a scene.
//  Tap = next scene. Hold the bar again = quit. Ends by itself after the
//  last scene and goes back to live weather. Made-up weather only: the
//  bottom bar is orange and says DEMO the whole time.
//  Real updates that come due during the reel run right after it.
//  Weather Recon Color v1.0  -  by Squirrel Hunter XP
// =====================================================================

#define DEMO_SCENES  7
#define DEMO_STEP_MS 5000
#define DEMO_NOW     13          // the reel pretends it is 1300

int demoStep = 0;
bool updPending = false;         // an update came due during the reel
AlertData alSave;
DrumData drSave;
// wxNew is free during the reel (no downloads run), so it holds the real weather

const char* DEMO_NAME[DEMO_SCENES] = {
  "SNOW DAY", "RAIN DAY", "YESTERDAY", "HIGH WIND", "SUMMER DAY", "OUTSIDE PAGE", "TOO HOT"
};
// which page each scene shows
const uint8_t DEMO_PAGE[DEMO_SCENES] = {0, 0, 0, PG_ALERTS, 0, PG_OUTSIDE, 0};

// one made-up day: daylight 0700-1800, tDay in daylight, tNight after dark
void demoFill(float tNow, int code, int wind, int gust, int hum,
              int tDay, int tNight, int dMax, int dMin,
              int pop, int pr100, int snowfall, int snowDepth) {
  memset(&wx, 0, sizeof(wx));
  time_t now = time(nullptr);
  wx.ok = true; wx.at = now;
  wx.tNow = tNow; wx.code = code; wx.wind = wind; wx.gust = gust; wx.hum = hum; wx.isDay = 1; wx.windDir = 290;
  wx.h0 = now - (time_t)DEMO_NOW * 3600;       // so "now" is hour 13
  for (int i = 0; i < HRS; i++) {
    int h = i % 24;
    bool day = h >= 7 && h < 18;
    wx.hDay[i] = day; wx.hT[i] = day ? tDay : tNight;
    wx.hGust[i] = gust; wx.hPop[i] = pop; wx.hPr[i] = pr100;
    wx.hSnow[i] = snowfall; wx.hCode[i] = code; wx.hSnowD[i] = snowDepth;
  }
  for (int d = 0; d < DAYS; d++) {
    wx.dTime[d] = wx.h0 + (time_t)d * 86400;
    wx.dRise[d] = wx.dTime[d] + 7 * 3600; wx.dSet[d] = wx.dTime[d] + 18 * 3600;
    wx.dMax[d] = dMax - (d % 3); wx.dMin[d] = dMin + (d % 2);
    wx.dCode[d] = code; wx.dPop[d] = pop; wx.dGust[d] = gust;
  }
  memset(&al, 0, sizeof(al)); al.ok = true; al.at = now;
  memset(&dr, 0, sizeof(dr)); dr.ok = true; dr.at = now;
}

void demoScene(int s) {
  switch (s) {
    case 0:   // SNOW DAY: 25, snowing, snow on the ground, red (too cold), 4 birds
      demoFill(25, 73, 8, 12, 88, 25, 18, 28, 18, 90, 30, 2, 8);
      break;
    case 1:   // RAIN DAY: 62 is green, but rain forces red, birds under the roof
      demoFill(62, 63, 8, 12, 94, 62, 55, 64, 54, 90, 150, 0, 0);
      break;
    case 2:   // YESTERDAY: 52, almost yellow, gusts 45 force red, 1 bird
      demoFill(52, 2, 28, 45, 55, 52, 40, 54, 38, 10, 0, 0, 0);
      for (int i = HRS - 120; i < HRS; i++) wx.hGust[i] = 20;   // calmer later in the week
      break;
    case 3:   // HIGH WIND WARNING on the Alerts page, flashing
      demoFill(50, 3, 35, 60, 50, 50, 40, 52, 38, 10, 0, 0, 0);
      al.level = 3; al.count = 1; al.major = true;
      strlcpy(al.name, "High Wind Warning", sizeof(al.name));
      al.ends = time(nullptr) + 8 * 3600;
      break;
    case 4:   // SUMMER DAY: 68, sun, full green, 5 birds
    case 5:   // OUTSIDE PAGE for the same summer week (day 3 rains)
      demoFill(68, 0, 3, 5, 45, 70, 56, 74, 55, 10, 0, 0, 0);
      for (int i = 0; i < HRS; i++) if (i / 24 == 3) { wx.hPop[i] = 80; wx.hPr[i] = 120; }
      break;
    case 6:   // TOO HOT: 88, past the 80 line, red
      demoFill(88, 0, 4, 6, 60, 88, 72, 91, 70, 10, 0, 0, 0);
      break;
  }
}
