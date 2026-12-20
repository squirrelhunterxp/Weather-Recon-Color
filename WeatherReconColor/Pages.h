#pragma once
// =====================================================================
//  Pages.h  -  Main, Alerts, Outside window, Settings (the rest in Pages2.h)
//  Tap anywhere = next page. Tap the bottom strip = update now.
//  Weather Recon Color v1.0  -  by Squirrel Hunter XP
// =====================================================================

#define C_SKY    0x1A6B    // dark blue box (snow / rain coming)
#define C_SKYTX  0x9E9F    // light blue text
#define C_OLIVE  0x4AE5    // header olive (Woodland-ish)
#define C_LGREEN 0x9E6B
#define C_PINK   0xF4B2

int page = 0;                 // PG_MAIN .. PG_SETTINGS (Settings.h)
bool updating = false;

// wrap text into lines that fit, centered. returns the y under the last line
int centerWrap(const char* s, int y, uint8_t size, uint16_t fg, uint16_t bg, int maxLines = 3) {
  int maxCh = SCREEN_W / (6 * size);
  char line[42]; int lines = 0;
  const char* p = s;
  while (*p && lines < maxLines) {
    int len = strlen(p);
    int take = len;
    if (len > maxCh) {
      take = maxCh;
      while (take > 0 && p[take] != ' ') take--;
      if (take == 0) take = maxCh;
    }
    memcpy(line, p, take); line[take] = 0;
    centerText(line, y, size, fg, bg);
    y += textH(size) + 6;
    p += take; while (*p == ' ') p++;
    lines++;
  }
  return y;
}
// biggest size (2 or 1) that fits on one line
uint8_t fitSize(const char* s) { return textW(s, 2) <= SCREEN_W - 8 ? 2 : 1; }


// ---------------- weather icons (drawn, ~56 x 44) ----------------
void cloud(int x, int y, uint16_t c) {
  tft.fillCircle(x + 16, y + 22, 11, c); tft.fillCircle(x + 30, y + 16, 14, c);
  tft.fillCircle(x + 44, y + 24, 10, c); tft.fillRect(x + 16, y + 22, 28, 12, c);
}
void sun(int x, int y) {
  tft.fillCircle(x + 28, y + 22, 11, C_YELLOW);
  for (int a = 0; a < 360; a += 45) {
    float r = a * DEG_TO_RAD;
    tft.drawLine(x + 28 + cos(r) * 15, y + 22 + sin(r) * 15, x + 28 + cos(r) * 21, y + 22 + sin(r) * 21, C_YELLOW);
  }
}
void moonIcon(int x, int y) { tft.fillCircle(x + 28, y + 22, 13, 0xEF7D); tft.fillCircle(x + 34, y + 17, 12, C_BLACK); }
void weatherIcon(int x, int y, int code, bool day) {
  if (code <= 1) { if (day) sun(x, y); else moonIcon(x, y); return; }
  if (code == 2) { if (day) sun(x - 10, y - 8); else moonIcon(x - 10, y - 8); cloud(x + 2, y + 6, 0xC618); return; }
  if (code == 45 || code == 48) { for (int i = 0; i < 4; i++) tft.fillRect(x + 6, y + 10 + i * 8, 44, 3, 0xA514); return; }
  cloud(x, y, code >= 95 ? 0x7BEF : 0xC618);
  if (code >= 95) { tft.fillTriangle(x + 28, y + 30, x + 20, y + 44, x + 30, y + 40, C_YELLOW); return; }
  if (isSnowCode(code)) { for (int i = 0; i < 4; i++) tft.fillCircle(x + 14 + i * 9, y + 40 + (i % 2) * 4, 2, C_WHITE); return; }
  if (isRainCode(code)) { for (int i = 0; i < 4; i++) tft.drawLine(x + 16 + i * 9, y + 36, x + 12 + i * 9, y + 44, 0x5D1F); return; }
}

// ---------------- bottom strip: update time, NO WI-FI, DEMO, TAP TO SET UP ----------------
#define BAR_Y 300
void drawBar() {
  char b[32];
  uint16_t bg = C_DKGRAY, fg = 0xBDF7;
  if (!cfg.ok) {                                         // never set up: the demo plays
    tft.fillRect(0, BAR_Y, SCREEN_W, SCREEN_H - BAR_Y, C_ORANGE);
    centerText("TAP TO SET UP", BAR_Y + 3, 2, C_BLACK, C_ORANGE);
    return;
  }
  if (demoOn) {                                          // made-up weather: orange, says DEMO
    snprintf(b, sizeof(b), "DEMO %s", DEMO_NAME[demoStep]);
    bg = C_ORANGE; fg = C_BLACK;
    tft.fillRect(0, BAR_Y, SCREEN_W, SCREEN_H - BAR_Y, bg);
    centerText(b, BAR_Y + 3, fitSize(b), fg, bg);
    return;
  }
  if (updating) { strlcpy(b, "UPDATING...", sizeof(b)); fg = C_YELLOW; }
  else if (offlineSince) {
    uint32_t m = (millis() - offlineSince) / 60000;
    snprintf(b, sizeof(b), "NO WI-FI %lu:%02lu", (unsigned long)(m / 60), (unsigned long)(m % 60));
    bg = C_RED; fg = C_WHITE;
  } else if (wx.ok) {
    char t[10]; fmtT(wx.at, t, sizeof(t));
    snprintf(b, sizeof(b), "upd %s", t);
  } else strlcpy(b, "no data yet", sizeof(b));
  tft.fillRect(0, BAR_Y, SCREEN_W, SCREEN_H - BAR_Y, bg);
  centerText(b, BAR_Y + 3, 2, fg, bg);
  // restart catcher: tiny note on the right, only after a surprise restart
  char r[20];
  if (restartNote(r, sizeof(r)) && SCREEN_W - textW(r, 1) - 3 > (SCREEN_W + textW(b, 2)) / 2 + 2) {
    tft.setTextSize(1); tft.setTextColor(C_ORANGE, bg);
    tft.setCursor(SCREEN_W - textW(r, 1) - 3, BAR_Y + 7); tft.print(r);
  }
}

void headerBar(const char* t) {
  tft.fillRect(0, 0, SCREEN_W, 24, C_OLIVE);
  centerText(t, 4, 2, C_WHITE, C_OLIVE);
}

// The town for the top of Main: drop "City of" etc, short forms, then cut with a dot
static const char* const SHORT_FROM[] = { "SAINT ", "MOUNT ", "FORT ", "PORT ", "NORTH ", "SOUTH ", "EAST ", "WEST ",
                                          " STATION", " HEIGHTS", " SPRINGS", " CENTER", " JUNCTION", " BEACH" };
static const char* const SHORT_TO[]   = { "ST ", "MT ", "FT ", "PT ", "N ", "S ", "E ", "W ",
                                          " STA", " HTS", " SPGS", " CTR", " JCT", " BCH" };
static const char* const DROP_WORDS[] = { "CITY OF ", "TOWN OF ", "VILLAGE OF ", " TOWNSHIP", " VILLAGE", " CITY" };
void townHeader(const char* name, char* out, int n) {
  String s = name; s.toUpperCase();
  int maxCh = (SCREEN_W - 8) / 12;                       // size 2 letters
  for (const char* d : DROP_WORDS) if ((int)s.length() > maxCh) s.replace(d, "");
  if ((int)s.length() > maxCh)
    for (size_t i = 0; i < sizeof(SHORT_FROM) / sizeof(SHORT_FROM[0]); i++) s.replace(SHORT_FROM[i], SHORT_TO[i]);
  s.trim();
  if ((int)s.length() > maxCh) { s = s.substring(0, maxCh - 1); s += "."; }
  strlcpy(out, s.c_str(), n);
}
void townBar() {
  char h[40];
  townHeader(cfg.town[0] ? cfg.town : APP_NAME, h, sizeof(h));
  headerBar(h);
}

// ---------------- page 1: Main (live sky, the bird bar, birds) ----------------
// a centered line at full size, wrapped onto more lines if it is long. returns new y
int rowText(const char* s, int y, uint16_t c, int maxLines = 2) {
  int maxCh = SCREEN_W / 12;
  if ((int)strlen(s) <= maxCh) { centerText(s, y, 2, c, C_BLACK); return y + 22; }
  return centerWrap(s, y, 2, c, C_BLACK, maxLines) - 6 + 4;
}
int rowNeed(const char* s) { return (int)strlen(s) <= SCREEN_W / 12 ? 22 : 42; }

void drawMain() {
  tft.fillScreen(C_BLACK);
  townBar();
  if (!wx.ok) { centerWrap("Getting the weather...", 120, 2, C_YELLOW, C_BLACK); drawBar(); return; }
  drawSky();
  townBar();                     // drawn again AFTER the sky so clouds never cover it
  drawBirds();
  drawTempBar(true);
  char b[48];
  int y = 182;
  const int yMax = BAR_Y - 2;
  centerText(wxText(wx.code), y, 2, C_YELLOW, C_BLACK); y += 22;
  snprintf(b, sizeof(b), "H%d L%d  Hum %d%%", tU(wx.dMax[0]), tU(wx.dMin[0]), wx.hum);
  centerText(b, y, fitSize(b), C_WHITE, C_BLACK); y += 22;
  // wind gets its own line, colored by gust: green <20, yellow 20-24, red 25+
  int g = wx.gust;
  uint16_t wc = g >= cfg.gust ? C_RED : g >= cfg.gust - 5 ? C_YELLOW : rgb(151, 196, 89);
  snprintf(b, sizeof(b), "Wind %d  Gust %d", wU(wx.wind), wU(g));
  centerText(b, y, fitSize(b), wc, C_BLACK); y += 22;
  // rows that come and go, most important first; whatever doesn't fit is left off
  bool badDay = al.level >= 2;
  if (badDay && y + 22 <= yMax) {
    snprintf(b, sizeof(b), "%s", al.name);
    uint16_t bc = al.level >= 3 ? C_RED : C_YELLOW, tc = al.level >= 3 ? C_WHITE : C_BLACK;
    uint8_t sz = fitSize(b);
    int w = min(SCREEN_W - 8, textW(b, sz) + 12);
    tft.fillRect((SCREEN_W - w) / 2, y - 2, w, textH(sz) + 4, bc);
    centerText(b, y, sz, tc, bc); y += 22;
  }
  char pt[32];
  if (precipSoon(pt, sizeof(pt)) && y + 22 <= yMax) {       // blue box, centered
    uint8_t sz = fitSize(pt);
    int w = textW(pt, sz) + 16;
    tft.fillRect((SCREEN_W - w) / 2, y - 3, w, textH(sz) + 6, C_SKY);
    centerText(pt, y, sz, C_SKYTX, C_SKY); y += 22;
  }
  tomorrowLine(b, sizeof(b));
  if (y + rowNeed(b) <= yMax + 4) y = rowText(b, y, C_LGREEN);
  if (dr.ok && dr.text[0] && y + rowNeed(dr.text) <= yMax + 4) y = rowText(dr.text, y, C_ORANGE);
  holidayLine(b, sizeof(b));
  if (b[0] && y + rowNeed(b) <= yMax + 4) y = rowText(b, y, C_PINK);
  drawBar();
}

// ---------------- page 2: Alerts ----------------
bool flashOn = false;
void drawAlertBox(bool lit) {
  if (al.level < 1) return;
  uint16_t bc = al.level >= 3 ? C_RED : al.level == 2 ? C_YELLOW : C_DKGRAY;
  uint16_t tc = al.level == 2 ? C_BLACK : C_WHITE;
  if (!lit) { bc = C_BLACK; tc = al.level >= 3 ? C_RED : al.level == 2 ? C_YELLOW : C_WHITE; }
  tft.fillRect(8, 32, SCREEN_W - 16, 124, bc);
  int y = 38;
  centerText(al.level >= 3 ? "WARNING" : al.level == 2 ? "WATCH" : "ADVISORY", y, 3, tc, bc); y += 30;
  y = centerWrap(al.name, y, 2, tc, bc, 2);
  if (al.level >= 2) { centerText(al.level >= 3 ? "act now" : "be ready", y, 2, tc, bc); y += 22; }
  if (al.ends) {
    struct tm e = *localtime(&al.ends);
    char t[10]; fmtHM(e.tm_hour, e.tm_min, t, sizeof(t));
    char b[24]; snprintf(b, sizeof(b), "until %s %s", DOW3[e.tm_wday], t);
    centerText(b, y, 2, tc, bc);
  }
}
void drawAlerts() {
  tft.fillScreen(C_BLACK);
  headerBar("ALERTS");
  int y;
  if (!isUS() && !demoOn) { centerWrap("Weather alerts come from the US weather service, so they are US only.", 60, 2, C_GRAY, C_BLACK, 4); y = 150; }
  else if (!al.ok) { centerText("Couldn't check", 70, 2, C_ORANGE, C_BLACK); y = 110; }
  else if (al.count == 0) {
    tft.drawRect(100, 40, 40, 40, C_GREEN); tft.drawRect(101, 41, 38, 38, C_GREEN);
    tft.drawLine(108, 60, 117, 70, C_GREEN); tft.drawLine(117, 70, 133, 50, C_GREEN);
    tft.drawLine(108, 61, 117, 71, C_GREEN); tft.drawLine(117, 71, 133, 51, C_GREEN);
    centerText("NO ALERTS", 92, 3, C_GREEN, C_BLACK);
    y = 130;
  } else {
    drawAlertBox(true);
    y = 164;
    if (al.count > 1) { char b[20]; snprintf(b, sizeof(b), "+%d more", al.count - 1); centerText(b, y, 1, C_GRAY, C_BLACK); y += 14; }
  }
  int g = maxGustNext(12);
  if (wx.ok && g >= cfg.gust - 5) { char b[28]; snprintf(b, sizeof(b), "Gusts to %d %s", wU(g), wUnit()); centerText(b, y, fitSize(b), C_YELLOW, C_BLACK); }
  y += 30;
  if (!cfg.drum) { drawBar(); return; }                 // Fort Drum switch is OFF
  // Fort Drum box, centered
  const char* ft = !dr.ok ? "Fort Drum: couldn't check" : dr.text[0] ? dr.text : "Fort Drum: Normal";
  uint8_t sz = fitSize(ft);
  int w = min(SCREEN_W - 8, textW(ft, sz) + 16);
  int h = sz == 2 ? 28 : 20;
  tft.drawRect((SCREEN_W - w) / 2, y, w, h, 0x8410);
  centerText(ft, y + (h - textH(sz)) / 2, sz, dr.text[0] ? C_ORANGE : C_WHITE, C_BLACK);
  drawBar();
}

// ---------------- page 3: Outside window (activity picked in setup) ----------------
void rideText(const Ride& r, char* b, int n) {
  char a[8], e[8];
  if (!r.any) { snprintf(b, n, "no %s - %s", ACT_WORD[cfg.act], r.why); for (char* p = b; *p; p++) *p = tolower(*p); return; }
  fmtH((hourOfIdx(r.endH - 1) + 1) % 24, e, sizeof(e));
  if (r.openNow) { snprintf(b, n, "OPEN till %s", e); return; }
  fmtH(hourOfIdx(r.startH), a, sizeof(a));
  snprintf(b, n, "%s-%s hi%d g%d", a, e, tU(r.maxT), wU(r.maxG));
}
void drawBike() {
  tft.fillScreen(C_BLACK);
  headerBar(ACT_TITLE[cfg.act]);
  if (!wx.ok) { centerWrap("Getting the weather...", 120, 2, C_YELLOW, C_BLACK); drawBar(); return; }
  Ride r[5];
  for (int d = 0; d < 5; d++) r[d] = rideFor(d);
  char b[40], h[8];
  int y = 32;
  tft.setTextSize(2); tft.setTextColor(C_WHITE, C_BLACK); tft.setCursor(10, y); tft.print("TODAY"); y += 22;
  rideText(r[0], b, sizeof(b));
  tft.setTextSize(fitSize(b)); tft.setTextColor(r[0].any ? C_LGREEN : 0xF4B2, C_BLACK); tft.setCursor(10, y); tft.print(b); y += 30;
  tft.setTextSize(2); tft.setTextColor(C_WHITE, C_BLACK); tft.setCursor(10, y); tft.print("TOMORROW"); y += 22;
  rideText(r[1], b, sizeof(b));
  tft.setTextSize(fitSize(b)); tft.setTextColor(r[1].any ? C_LGREEN : 0xF4B2, C_BLACK); tft.setCursor(10, y); tft.print(b); y += 34;
  // 5-day strip: filled = good day, day letter under each square
  int sq = 30, gap = 12, x0 = (SCREEN_W - (5 * sq + 4 * gap)) / 2;
  for (int d = 0; d < 5; d++) {
    int x = x0 + d * (sq + gap);
    if (r[d].any) tft.fillRect(x, y, sq, sq, C_LGREEN);
    else { tft.drawRect(x, y, sq, sq, C_GRAY); tft.drawRect(x + 1, y + 1, sq - 2, sq - 2, C_GRAY); }
    tft.setTextSize(2); tft.setTextColor(C_WHITE, C_BLACK);
    tft.setCursor(x + (sq - 12) / 2, y + sq + 6); tft.print(DOW1[dowOfDay(d)]);
  }
  y += sq + 34;
  // push line (TOMORROW spelled out)
  const char* w = ACT_WORD[cfg.act];
  if (r[0].openNow) { fmtH((hourOfIdx(r[0].endH - 1) + 1) % 24, h, sizeof(h)); snprintf(b, sizeof(b), "GO NOW - OPEN TILL %s", h); }
  else if (r[0].any) { fmtH(hourOfIdx(r[0].startH), h, sizeof(h)); snprintf(b, sizeof(b), "%s TODAY %s", w, h); }
  else if (r[1].any) { fmtH(hourOfIdx(r[1].startH), h, sizeof(h)); snprintf(b, sizeof(b), "NEXT %s TOMORROW %s", w, h); }
  else {
    int d = 2; while (d < 5 && !r[d].any) d++;
    if (d < 5) snprintf(b, sizeof(b), "NO %s TILL %s", w, DOW3[dowOfDay(d)]);
    else {
      int cold = 0; for (int k = 0; k < 5; k++) if (!strcmp(r[k].why, "COLD")) cold++;
      strlcpy(b, cold >= 4 ? "TOO COLD ALL WEEK" : "NO GOOD DAYS AHEAD", sizeof(b));
    }
  }
  for (char* p = b; *p; p++) *p = toupper(*p);
  centerWrap(b, y, 2, C_YELLOW, C_BLACK, 2);
  drawBar();
}

// ---------------- page 4: Settings ----------------
const Btn B_SETUP = {10, 206, 220, 36};
const Btn B_DAYS  = {0, 126, 240, 20};   // tap the Forecast row = 3 <-> 5 days
const Btn B_SOUND = {0, 166, 240, 20};   // tap the Sound row = OFF <-> ON (test beep)
const Btn B_TOUCH = {10, 250, 105, 40};
const Btn B_RESET = {125, 250, 105, 40};
void setRow(int y, const char* k, const char* v) {
  tft.setTextSize(1); tft.setTextColor(C_GRAY, C_BLACK); tft.setCursor(10, y); tft.print(k);
  bool big = textW(v, 2) <= SCREEN_W - 76;
  tft.setTextSize(big ? 2 : 1);
  tft.setTextColor(C_WHITE, C_BLACK); tft.setCursor(70, big ? y - 4 : y); tft.print(v);
}
void drawSettings() {
  tft.fillScreen(C_BLACK);
  headerBar("SETTINGS");
  char b[48];
  snprintf(b, sizeof(b), "%s%s%s", cfg.town, cfg.state[0] ? ", " : "", cfg.state);
  setRow(32, "Town", b);
  setRow(52, "Wi-Fi", cfg.ssid);
  setRow(72, "Outside", ACT_NAME[cfg.act]);
  snprintf(b, sizeof(b), "%s, %s", cfg.metric ? "C" : "F", wUnit());
  setRow(92, "Units", b);
  setRow(112, "Clock", cfg.h24 ? "24 hour" : "12 hour");
  snprintf(b, sizeof(b), "%d days  (tap)", cfg.days);
  setRow(132, "Forecast", b);
  setRow(152, "Ft Drum", cfg.drum ? "ON" : "OFF");
  setRow(172, "Sound", cfg.sound ? "ON, buzzer D0 (tap)" : "OFF  (tap)");
  tft.setTextSize(1); tft.setTextColor(C_GRAY, C_BLACK); tft.setCursor(10, 192); tft.print("v" TEST_VERSION "  by Squirrel Hunter XP");
  drawBtn(B_SETUP, "WI-FI / TOWN", C_DKGRAY, C_WHITE);
  drawBtn(B_TOUCH, "FIX TOUCH", C_DKGRAY, C_WHITE);
  drawBtn(B_RESET, "RESET", C_RED, C_WHITE);
  drawBar();
}

