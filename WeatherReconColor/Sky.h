#pragma once
// =====================================================================
//  Sky.h  -  Main page pieces:
//   - LIVE SKY band on top: time of day (day / sunrise-sunset glow / night)
//     + weather (clear, partly, overcast, fog, rain, snow, storm), the real
//     moon phase + stars on clear nights, overcast night = charcoal, snow
//     pile only when there is real snow on the ground
//   - TEMPERATURE BAR = the traffic light: zones from the activity picked in
//     setup, red "too hot" line, red when gusts are too strong or rain within 2 hours
//   - BIRDS standing on the bar, the widget scale; raptor on some 5-bird
//     days, July 4th bald eagle; rain = they huddle under a roof
//  Weather Recon Color v1.0  -  by Squirrel Hunter XP
// =====================================================================

uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return tft.color565(r, g, b); }
void degree(int x, int y, int r, uint16_t c) { tft.drawCircle(x, y, r, c); tft.drawCircle(x, y, r - 1, c); }

#define SKY_Y   24
#define SKY_H   98        // sky band 24..121
#define BIRD_Y  146       // birds stand on the bar top
#define TBAR_Y  146       // temperature bar 146..160
#define TBAR_H  14
#define TBAR_X  12
#define TBAR_W  216

// ---------------- moon phase (0 = new, 0.5 = full) ----------------
float moonAge() {
  double days = ((double)time(nullptr) - 947182440.0) / 86400.0;
  double a = fmod(days, 29.530588853); if (a < 0) a += 29.530588853;
  return (float)(a / 29.530588853);
}
void drawMoon(int cx, int cy, int r, uint16_t sky) {
  float p = moonAge();
  tft.fillCircle(cx, cy, r, rgb(240, 230, 200));
  if (p < 0.03 || p > 0.97) { tft.fillCircle(cx, cy, r, rgb(70, 70, 90)); return; }   // new moon: dim disc
  // shadow disc slides across: waxing = light on the right, waning = light on the left
  float f = p < 0.5 ? p / 0.5 : (1 - p) / 0.5;          // 0 new .. 1 full
  int off = (int)(f * 2 * r + 0.5);
  if (off >= 2 * r) return;                              // full
  if (p < 0.5) tft.fillCircle(cx - off, cy, r, sky);
  else tft.fillCircle(cx + off, cy, r, sky);
}

void cloudAt(int x, int y, uint16_t c, int s = 10) {
  tft.fillCircle(x, y, s, c); tft.fillCircle(x + s + 3, y - s / 2, s + 2, c);
  tft.fillCircle(x + 2 * s + 6, y, s - 1, c); tft.fillRect(x, y, 2 * s + 6, s, c);
}

// ---------------- the sky band ----------------
void drawSky() {
  int code = wx.code;
  time_t now = time(nullptr);
  bool day = wx.isDay;
  bool glow = (labs((long)(now - wx.dRise[0])) < 1800) || (labs((long)(now - wx.dSet[0])) < 1800);
  bool snow = isSnowCode(code), rain = isRainCode(code) && code < 95, storm = code >= 95;
  bool fog = code == 45 || code == 48;
  bool over = code == 3 || rain || snow || storm || fog;
  bool partly = code == 2;
  uint16_t sky;
  if (storm) sky = day ? rgb(47, 53, 64) : rgb(24, 26, 34);
  else if (day) sky = over ? (rain ? rgb(95, 104, 115) : snow ? rgb(154, 163, 173) : fog ? rgb(167, 173, 179) : rgb(138, 146, 156))
                           : partly ? rgb(93, 155, 214) : rgb(74, 144, 217);
  else sky = over ? (snow ? rgb(28, 36, 51) : rgb(28, 31, 38)) : rgb(12, 26, 58);
  tft.fillRect(0, SKY_Y, SCREEN_W, SKY_H, sky);
  if (glow && !over) {                                   // sunrise / sunset glow
    tft.fillRect(0, SKY_Y + 56, SCREEN_W, 26, rgb(216, 90, 48));
    tft.fillRect(0, SKY_Y + 82, SCREEN_W, 16, rgb(239, 159, 39));
  }
  // sun / moon / stars
  if (!over) {
    if (day) tft.fillCircle(196, SKY_Y + 34, 16, C_YELLOW);
    else {
      static const uint8_t SX[] = {120, 150, 214, 96, 170, 228, 140, 108};
      static const uint8_t SY[] = {8, 26, 12, 40, 78, 60, 88, 70};
      for (int i = 0; i < 8; i++) tft.drawPixel(SX[i], SKY_Y + SY[i], C_WHITE);
      drawMoon(196, SKY_Y + 34, 15, sky);
    }
    if (partly) cloudAt(182, SKY_Y + 54, day ? rgb(242, 242, 242) : rgb(85, 96, 122), 11);
  } else {                                               // cloud deck across the top
    uint16_t cc = day ? (storm ? rgb(74, 82, 96) : rgb(179, 184, 190)) : (storm ? rgb(46, 51, 60) : rgb(46, 51, 60));
    if (fog) {
      for (int i = 0; i < 5; i++) tft.fillRect(0, SKY_Y + 12 + i * 18, SCREEN_W, 6, rgb(201, 205, 209));
    } else {
      for (int x = 0; x < SCREEN_W + 30; x += 34) tft.fillCircle(x, SKY_Y + 4, 18, cc);
    }
    if (rain) for (int i = 0; i < 9; i++) {
      int x = 120 + (i * 37) % 112, y = SKY_Y + 30 + (i * 23) % 56;
      tft.drawLine(x, y, x - 4, y + 10, rgb(133, 183, 235));
    }
    if (snow) for (int i = 0; i < 10; i++) tft.fillCircle(116 + (i * 41) % 118, SKY_Y + 28 + (i * 19) % 60, 2, C_WHITE);
    if (storm) {
      tft.fillTriangle(200, SKY_Y + 24, 186, SKY_Y + 58, 198, SKY_Y + 54, C_YELLOW);
      tft.fillTriangle(198, SKY_Y + 54, 192, SKY_Y + 80, 210, SKY_Y + 46, C_YELLOW);
    }
  }
  // snow on the ground (real snow depth >= 1 cm)
  if (wx.hSnowD[nowIdx()] >= 1) tft.fillRect(0, SKY_Y + SKY_H - 6, SCREEN_W, 6, rgb(242, 242, 242));
  // big temperature with a dark shadow so it reads on a bright sky
  char b[8]; snprintf(b, sizeof(b), "%d", tU(wx.tNow));
  tft.setTextSize(6);
  tft.setTextColor(C_BLACK); tft.setCursor(16, SKY_Y + 30); tft.print(b);
  tft.setTextColor(C_WHITE); tft.setCursor(14, SKY_Y + 28); tft.print(b);
  int tw = textW(b, 6);
  degree(14 + tw + 7, SKY_Y + 34, 5, C_WHITE);
  // sunrise / sunset, small, under the temperature (inside the sky)
  char rs[10], ss[10]; fmtT(wx.dRise[0], rs, sizeof(rs)); fmtT(wx.dSet[0], ss, sizeof(ss));
  char line[32]; snprintf(line, sizeof(line), "Rise %s  Set %s", rs, ss);
  tft.setTextSize(1);
  tft.setTextColor(C_BLACK); tft.setCursor(15, SKY_Y + 81); tft.print(line);
  tft.setTextColor(C_WHITE); tft.setCursor(14, SKY_Y + 80); tft.print(line);
}

// ---------------- birds  ----------------
// gust: <7 = 5 spread · 7-15 = 4 · 15-20 = 3 spread · 20-30 = 3 huddled
//       30-40 = 2 · 40-50 = 1 · 50+ = 0
int birdGust() { return max(wx.gust, maxGustNext(2)); }   // worst in the next 2 hours
void birdCount(int g, int& n, bool& huddled) {
  huddled = false;
  if (g < 7) n = 5; else if (g < 15) n = 4; else if (g < 20) n = 3;
  else if (g < 30) { n = 3; huddled = true; } else if (g < 40) { n = 2; huddled = true; }
  else if (g < 50) { n = 1; } else n = 0;
}
void bird(int x, int yFeet, bool lean) {            // dark gray, orange beak (widget birds)
  uint16_t c = rgb(58, 61, 64);
  int bx = x, by = yFeet - 7, hx = x + 6, hy = yFeet - 14;
  if (lean) { hx = x + 8; hy = yFeet - 12; }
  tft.fillCircle(bx, by, 7, c);
  tft.fillCircle(hx, hy, 4, c);
  tft.fillTriangle(hx + 4, hy - 1, hx + 9, hy + 1, hx + 4, hy + 2, rgb(239, 159, 39));
  tft.drawPixel(hx + 1, hy - 1, C_WHITE);
}
void raptor(int x, int yFeet, bool bald) {          // eagle / falcon / hawk = still 5
  uint16_t body = rgb(110, 70, 35);
  tft.fillCircle(x, yFeet - 10, 10, body);
  tft.fillTriangle(x - 10, yFeet - 6, x - 22, yFeet - 2, x - 8, yFeet - 14, body);
  tft.fillCircle(x + 8, yFeet - 22, 6, bald ? C_WHITE : rgb(150, 110, 60));
  tft.fillTriangle(x + 13, yFeet - 24, x + 19, yFeet - 21, x + 13, yFeet - 19, C_YELLOW);
}
bool isJuly4() { time_t t = time(nullptr); struct tm* l = localtime(&t); return l->tm_mon == 6 && l->tm_mday == 4; }
bool rainingNow() {                                   // rain only (snow = no roof)
  int i = nowIdx();
  if (isSnowCode(wx.code) || wx.hSnow[i] > 0) return false;
  return isRainCode(wx.code) || wx.hPr[i] >= 10;
}

void drawBirds() {
  tft.fillRect(0, SKY_Y + SKY_H, SCREEN_W, TBAR_Y - (SKY_Y + SKY_H), C_BLACK);
  int n; bool huddled; birdCount(birdGust(), n, huddled);
  bool shelter = rainingNow();
  if (shelter) {                                     // a roof over the bar, on 2 posts standing on it
    uint16_t wood = rgb(138, 106, 58);
    tft.fillRect(TBAR_X + 4, TBAR_Y - 24, 3, 24, wood);
    tft.fillRect(TBAR_X + TBAR_W - 7, TBAR_Y - 24, 3, 24, wood);
    tft.fillTriangle(TBAR_X - 2, TBAR_Y - 22, TBAR_X + TBAR_W / 2, TBAR_Y - 30, TBAR_X + TBAR_W + 2, TBAR_Y - 22, rgb(160, 40, 40));
    huddled = true;
  }
  if (n == 5) {
    time_t t = time(nullptr); struct tm* l = localtime(&t);
    int doy = l->tm_yday, h = l->tm_hour;
    if (isJuly4()) { raptor(120, TBAR_Y, true); return; }        // bald eagle lands on a 5-bird day
    if ((doy * 24 + h) % 5 == 0) { raptor(120, TBAR_Y, false); return; }   // sometimes one raptor = 5
  } else if (isJuly4()) {                            // not a 5-bird day: he circles and can't land
    uint16_t c = rgb(110, 70, 35);
    tft.drawLine(150, SKY_Y + 70, 162, SKY_Y + 64, c); tft.drawLine(162, SKY_Y + 64, 174, SKY_Y + 70, c);
  }
  if (n == 0) return;
  int span = huddled ? 22 : 40;
  int x0 = 120 - (n - 1) * span / 2;
  for (int i = 0; i < n; i++) bird(x0 + i * span, TBAR_Y, huddled);
}

// ---------------- the temperature bar (the traffic light) ----------------
// zones come from the activity picked in setup (Bike = 42 / 45 / 55 / 75 / 80)
uint16_t zoneColor(int t, bool blink) {
  if (t < zErrand()) return C_RED;
  if (t < zOk()) return blink ? C_YELLOW : rgb(60, 50, 0);       // flashing yellow: errands only
  if (t < zGood()) return C_YELLOW;
  if (t < zWarm()) return rgb(99, 200, 34);
  if (t < zHot()) return C_YELLOW;
  return C_RED;
}
int barX(int t) { int lo = zBarMin(), hi = zBarMax(); t = constrain(t, lo, hi); return TBAR_X + (t - lo) * TBAR_W / (hi - lo); }
// red override: gusts too strong or rain in the next 2 hours
const char* barOverride() {
  if (birdGust() >= cfg.gust) return "gusts";
  int i0 = nowIdx();
  for (int i = i0; i <= i0 + 2 && i < HRS; i++) if (wx.hPr[i] >= RIDE_PR100 || wx.hPop[i] >= RIDE_POP)
      return (isSnowCode(wx.hCode[i]) || wx.hSnow[i] > 0) ? "snow soon" : "rain soon";
  return nullptr;
}
bool barNeedsBlink() { int t = lroundf(wx.tNow); return !barOverride() && t >= zErrand() && t < zOk(); }
void drawTempBar(bool blink) {
  int t = lroundf(wx.tNow);
  const char* ov = barOverride();
  uint16_t fill = ov ? C_RED : zoneColor(t, blink);
  tft.fillRoundRect(TBAR_X, TBAR_Y, TBAR_W, TBAR_H, 3, rgb(30, 30, 30));
  int w = max(6, barX(t) - TBAR_X);
  tft.fillRoundRect(TBAR_X, TBAR_Y, w, TBAR_H, 3, fill);
  // zone strip under the bar
  int y = TBAR_Y + TBAR_H + 2;
  tft.fillRect(barX(zBarMin()), y, barX(zErrand()) - barX(zBarMin()), 4, rgb(163, 45, 45));
  tft.fillRect(barX(zErrand()), y, barX(zGood()) - barX(zErrand()), 4, rgb(239, 159, 39));
  tft.fillRect(barX(zGood()), y, barX(zWarm()) - barX(zGood()), 4, rgb(99, 153, 34));
  tft.fillRect(barX(zWarm()), y, barX(zHot()) - barX(zWarm()), 4, rgb(239, 159, 39));
  tft.fillRect(barX(zHot()), y, barX(zBarMax()) - barX(zHot()), 4, rgb(163, 45, 45));
  // red "too hot" line: stays inside the bar + zone strip
  // (it used to poke up into the bird row)
  tft.fillRect(barX(zHot()) - 1, TBAR_Y, 3, TBAR_H + 6, C_RED);
  // labels
  tft.fillRect(0, y + 6, SCREEN_W, 10, C_BLACK);
  tft.setTextSize(1);
  if (ov) {
    char b[32]; if (!strcmp(ov, "gusts")) snprintf(b, sizeof(b), "RED: gusts %d+ %s", wU(cfg.gust), wUnit()); else snprintf(b, sizeof(b), "RED: %s", ov);
    centerText(b, y + 6, 1, C_RED, C_BLACK);
  } else {
    char g[16], h[8];
    snprintf(g, sizeof(g), "%d-%d", tU(zGood()), tU(zWarm()));
    snprintf(h, sizeof(h), "%d", tU(zHot()));
    tft.setTextColor(rgb(151, 196, 89), C_BLACK); tft.setCursor((barX(zGood()) + barX(zWarm())) / 2 - textW(g, 1) / 2, y + 6); tft.print(g);
    tft.setTextColor(C_RED, C_BLACK); tft.setCursor(barX(zHot()) - textW(h, 1) / 2, y + 6); tft.print(h);
  }
}
