#pragma once
// =====================================================================
//  Pages2.h  -  the pages like Weather Recon (e-paper), in color:
//   FORECAST (3 or 5 days), NEXT 12 HOURS (temperature line + rain/snow
//   bars), WIND (now + gust chart), SUN & MOON.
//  Weather Recon Color v1.0  -  by Squirrel Hunter XP
// =====================================================================

// ---------------- small weather picture for a weather code ----------------
void miniIcon(int cx, int cy, int code) {
  bool snow = isSnowCode(code), storm = code >= 95, rain = isRainCode(code) && !storm;
  bool fog = code == 45 || code == 48, cloudy = code == 3 || rain || snow || storm || fog;
  if (code <= 1) { tft.fillCircle(cx, cy, 9, C_YELLOW); return; }
  if (code == 2) tft.fillCircle(cx + 5, cy - 5, 7, C_YELLOW);
  uint16_t cc = storm ? rgb(90, 95, 110) : cloudy ? rgb(170, 175, 185) : C_WHITE;
  tft.fillCircle(cx - 6, cy + 1, 6, cc); tft.fillCircle(cx + 1, cy - 3, 8, cc); tft.fillCircle(cx + 8, cy + 2, 5, cc);
  tft.fillRect(cx - 6, cy + 1, 14, 6, cc);
  if (fog) for (int k = 0; k < 3; k++) tft.drawFastHLine(cx - 10, cy + 10 + 3 * k, 20, C_GRAY);
  if (rain) for (int k = -1; k <= 1; k++) tft.drawLine(cx + 5 * k, cy + 10, cx + 5 * k - 2, cy + 15, rgb(80, 160, 255));
  if (snow) for (int k = -1; k <= 1; k++) tft.fillCircle(cx + 5 * k, cy + 12, 1, C_WHITE);
  if (storm) { tft.drawLine(cx + 1, cy + 8, cx - 2, cy + 13, C_YELLOW); tft.drawLine(cx - 2, cy + 13, cx + 2, cy + 13, C_YELLOW); tft.drawLine(cx + 2, cy + 13, cx - 1, cy + 18, C_YELLOW); }
}

// color for a temperature, the same zones as the bird bar
uint16_t tempColor(int t) {
  if (t < zErrand() || t >= zHot()) return rgb(240, 110, 110);
  if (t < zGood() || t >= zWarm()) return C_YELLOW;
  return rgb(130, 220, 90);
}

// ---------------- FORECAST: 3 or 5 days ----------------
void drawForecast() {
  tft.fillScreen(C_BLACK);
  char h[20]; snprintf(h, sizeof(h), "%d-DAY FORECAST", cfg.days);
  headerBar(h);
  if (!wx.ok) { centerWrap("Getting the weather...", 120, 2, C_YELLOW, C_BLACK); drawBar(); return; }
  int n = cfg.days, top = 28, rowH = (BAR_Y - 4 - top) / n;
  char b[24];
  for (int d = 0; d < n; d++) {
    int y = top + d * rowH, cy = y + rowH / 2;
    if (d) tft.drawFastHLine(8, y, SCREEN_W - 16, C_DKGRAY);
    const char* dn = d == 0 ? "TODAY" : DOW3[dowOfDay(d)];
    if (n == 3) {                                        // 3 days: big rows
      tft.setTextSize(2); tft.setTextColor(C_WHITE, C_BLACK); tft.setCursor(10, y + 8); tft.print(dn);
      miniIcon(205, y + 20, wx.dCode[d]);
      tft.setTextSize(3); tft.setTextColor(tempColor(wx.dMax[d]), C_BLACK);
      snprintf(b, sizeof(b), "%d", tU(wx.dMax[d])); tft.setCursor(10, y + 32); tft.print(b);
      int x = 10 + textW(b, 3) + 6;
      tft.setTextSize(2); tft.setTextColor(rgb(120, 170, 255), C_BLACK);
      snprintf(b, sizeof(b), "/%d", tU(wx.dMin[d])); tft.setCursor(x, y + 38); tft.print(b);
      centerText(wxText(wx.dCode[d]), y + 8, 1, C_LGREEN, C_BLACK);
      tft.setTextSize(1); tft.setTextColor(C_GRAY, C_BLACK);
      snprintf(b, sizeof(b), "rain %d%%", wx.dPop[d]); tft.setCursor(130, y + 36); tft.print(b);
      snprintf(b, sizeof(b), "gust %d %s", wU(wx.dGust[d]), wUnit()); tft.setCursor(130, y + 50); tft.print(b);
      if (wx.dGust[d] >= cfg.gust) { tft.setTextColor(rgb(240, 110, 110), C_BLACK); tft.setCursor(130, y + 50); tft.print(b); }
    } else {                                             // 5 days: one line each
      tft.setTextSize(2); tft.setTextColor(d == 0 ? C_YELLOW : C_WHITE, C_BLACK); tft.setCursor(8, cy - 7); tft.print(DOW3[dowOfDay(d)]);
      miniIcon(70, cy - 2, wx.dCode[d]);
      tft.setTextColor(tempColor(wx.dMax[d]), C_BLACK);
      snprintf(b, sizeof(b), "%d", tU(wx.dMax[d])); tft.setCursor(96, cy - 7); tft.print(b);
      tft.setTextColor(rgb(120, 170, 255), C_BLACK);
      snprintf(b, sizeof(b), "/%d", tU(wx.dMin[d])); tft.setCursor(96 + textW("000", 2) - 4, cy - 7); tft.print(b);
      tft.setTextSize(1);
      tft.setTextColor(wx.dPop[d] >= RIDE_POP ? rgb(80, 160, 255) : C_GRAY, C_BLACK);
      snprintf(b, sizeof(b), "%d%%", wx.dPop[d]); tft.setCursor(186, cy - 9); tft.print(b);
      tft.setTextColor(wx.dGust[d] >= cfg.gust ? rgb(240, 110, 110) : C_GRAY, C_BLACK);
      snprintf(b, sizeof(b), "g%d", wU(wx.dGust[d])); tft.setCursor(186, cy + 3); tft.print(b);
    }
  }
  drawBar();
}

// ---------------- NEXT 12 HOURS: temperature line + rain/snow bars ----------------
void drawHours() {
  tft.fillScreen(C_BLACK);
  headerBar("NEXT 12 HOURS");
  if (!wx.ok) { centerWrap("Getting the weather...", 120, 2, C_YELLOW, C_BLACK); drawBar(); return; }
  int i0 = nowIdx(), N = 13;
  if (i0 + N > HRS) i0 = HRS - N;
  int lo = 200, hi = -200;
  for (int k = 0; k < N; k++) { lo = min(lo, (int)wx.hT[i0 + k]); hi = max(hi, (int)wx.hT[i0 + k]); }
  if (hi - lo < 6) { int m = (hi + lo) / 2; lo = m - 3; hi = m + 3; }
  const int X0 = 16, X1 = SCREEN_W - 16, YT = 52, YB = 166, PB = 280, PT = 216;   // hour labels under YB, chance label at PT-16
  auto px = [&](int k) { return X0 + k * (X1 - X0) / (N - 1); };
  auto py = [&](int t) { return YB - (t - lo) * (YB - YT) / (hi - lo); };
  // zone lines the temperature crosses
  int zs[3] = { zGood(), zWarm(), zHot() };
  for (int z : zs) if (z > lo && z < hi) {
    int y = py(z);
    for (int x = X0; x < X1; x += 6) tft.drawFastHLine(x, y, 3, z == zHot() ? rgb(160, 50, 50) : rgb(60, 90, 50));
  }
  char b[16];
  for (int k = 0; k + 1 < N; k++) {                      // the line, colored by zone
    int t1 = wx.hT[i0 + k], t2 = wx.hT[i0 + k + 1];
    uint16_t c = tempColor(t1);
    tft.drawLine(px(k), py(t1), px(k + 1), py(t2), c);
    tft.drawLine(px(k), py(t1) + 1, px(k + 1), py(t2) + 1, c);
  }
  for (int k = 0; k < N; k += 3) {                       // dots + numbers every 3 hours
    int t = wx.hT[i0 + k];
    tft.fillCircle(px(k), py(t), 3, tempColor(t));
    snprintf(b, sizeof(b), "%d", tU(t));
    tft.setTextSize(1); tft.setTextColor(C_WHITE, C_BLACK);
    tft.setCursor(constrain(px(k) - textW(b, 1) / 2, 0, SCREEN_W - textW(b, 1)), py(t) - 13); tft.print(b);
    fmtH(hourOfIdx(i0 + k), b, sizeof(b));
    tft.setTextColor(C_GRAY, C_BLACK);
    tft.setCursor(constrain(px(k) - textW(b, 1) / 2, 0, SCREEN_W - textW(b, 1)), YB + 8); tft.print(b);
  }
  // rain / snow chance bars
  tft.setTextSize(1); tft.setTextColor(C_GRAY, C_BLACK); tft.setCursor(X0, PT - 16); tft.print("rain / snow chance");
  tft.drawFastHLine(X0, PB, X1 - X0, C_DKGRAY);
  int bw = (X1 - X0) / N - 2;
  for (int k = 0; k < N; k++) {
    int i = i0 + k, h = wx.hPop[i] * (PB - PT) / 100;
    bool sn = wx.hSnow[i] > 0 || isSnowCode(wx.hCode[i]);
    if (h > 0) tft.fillRect(px(k) - bw / 2, PB - h, bw, h, sn ? C_WHITE : rgb(70, 140, 255));
  }
  int mx = 0; for (int k = 0; k < N; k++) mx = max(mx, (int)wx.hPop[i0 + k]);
  snprintf(b, sizeof(b), "max %d%%", mx);
  tft.setTextColor(mx >= RIDE_POP ? rgb(80, 160, 255) : C_GRAY, C_BLACK);
  tft.setCursor(X1 - textW(b, 1), PT - 16); tft.print(b);
  drawBar();
}

// ---------------- WIND: now + compass + gust chart ----------------
const char* compass16(int deg) {
  static const char* const D[16] = {"N","NNE","NE","ENE","E","ESE","SE","SSE","S","SSW","SW","WSW","W","WNW","NW","NNW"};
  return D[((deg % 360 + 360) % 360 * 16 + 180) / 360 % 16];
}
void drawWind() {
  tft.fillScreen(C_BLACK);
  headerBar("WIND");
  if (!wx.ok) { centerWrap("Getting the weather...", 120, 2, C_YELLOW, C_BLACK); drawBar(); return; }
  int g = birdGust();
  uint16_t gc = g >= cfg.gust ? rgb(240, 110, 110) : g >= cfg.gust - 5 ? C_YELLOW : rgb(130, 220, 90);
  char b[24];
  // compass on the left: arrow points where the wind is going
  int cx = 58, cy = 82, r = 40;
  tft.drawCircle(cx, cy, r, C_GRAY); tft.drawCircle(cx, cy, r - 1, C_DKGRAY);
  tft.setTextSize(1); tft.setTextColor(C_GRAY, C_BLACK);
  tft.setCursor(cx - 2, cy - r - 10); tft.print("N");
  float a = (wx.windDir + 180) * DEG_TO_RAD;              // blowing toward
  int tx = cx + (int)(sinf(a) * (r - 6)), ty = cy - (int)(cosf(a) * (r - 6));
  int bx = cx - (int)(sinf(a) * (r - 14)), by = cy + (int)(cosf(a) * (r - 14));
  tft.drawLine(bx, by, tx, ty, gc); tft.drawLine(bx + 1, by, tx + 1, ty, gc);
  float l = a + 2.6f, rr = a - 2.6f;
  tft.fillTriangle(tx, ty, tx + (int)(sinf(l) * 12), ty - (int)(cosf(l) * 12), tx + (int)(sinf(rr) * 12), ty - (int)(cosf(rr) * 12), gc);
  // numbers on the right
  tft.setTextSize(1); tft.setTextColor(C_GRAY, C_BLACK); tft.setCursor(116, 42); tft.print("WIND");
  snprintf(b, sizeof(b), "%d", wU(wx.wind));
  tft.setTextSize(3); tft.setTextColor(C_WHITE, C_BLACK); tft.setCursor(116, 54); tft.print(b);
  tft.setTextSize(1); tft.setTextColor(C_GRAY, C_BLACK); tft.setCursor(176, 42); tft.print("GUSTS");
  snprintf(b, sizeof(b), "%d", wU(wx.gust));
  tft.setTextSize(3); tft.setTextColor(gc, C_BLACK); tft.setCursor(176, 54); tft.print(b);
  snprintf(b, sizeof(b), "%s  from %s", wUnit(), compass16(wx.windDir));
  tft.setTextSize(1); tft.setTextColor(C_WHITE, C_BLACK); tft.setCursor(116, 86); tft.print(b);
  int birds = g < 7 ? 5 : g < 15 ? 4 : g < 30 ? 3 : g < 40 ? 2 : g < 50 ? 1 : 0;
  snprintf(b, sizeof(b), "%d bird%s on the bar", birds, birds == 1 ? "" : "s");
  tft.setTextColor(C_GRAY, C_BLACK); tft.setCursor(116, 104); tft.print(b);
  // gust chart, next 12 hours, with your gust limit
  const int X0 = 16, X1 = SCREEN_W - 16, YT = 158, YB = 262, N = 12;
  int i0 = nowIdx(); if (i0 + N > HRS) i0 = HRS - N;
  int top = cfg.gust + 15;
  for (int k = 0; k < N; k++) top = max(top, (int)wx.hGust[i0 + k] + 5);
  tft.setTextSize(1); tft.setTextColor(C_GRAY, C_BLACK); tft.setCursor(X0, YT - 22); tft.print("GUSTS, NEXT 12 HOURS");
  int bw = (X1 - X0) / N - 3;
  for (int k = 0; k < N; k++) {
    int gg = wx.hGust[i0 + k], h = gg * (YB - YT) / top, x = X0 + k * (X1 - X0) / N;
    uint16_t c = gg >= cfg.gust ? rgb(240, 110, 110) : gg >= cfg.gust - 5 ? C_YELLOW : rgb(99, 153, 34);
    if (h > 0) tft.fillRect(x, YB - h, bw, h, c);
    if (k % 3 == 0) { fmtH(hourOfIdx(i0 + k), b, sizeof(b)); tft.setTextColor(C_GRAY, C_BLACK); tft.setCursor(x, YB + 6); tft.print(b); }
  }
  int ly = YB - cfg.gust * (YB - YT) / top;               // your limit line
  for (int x = X0; x < X1; x += 6) tft.drawFastHLine(x, ly, 3, rgb(240, 110, 110));
  snprintf(b, sizeof(b), "- - limit %d", wU(cfg.gust));     // label above the chart, never on the bars
  tft.setTextColor(rgb(240, 110, 110), C_BLACK); tft.setCursor(X1 - textW(b, 1), YT - 22); tft.print(b);
  tft.drawFastHLine(X0, YB, X1 - X0, C_DKGRAY);
  drawBar();
}

// ---------------- SUN & MOON ----------------
void drawSunMoon() {
  tft.fillScreen(C_BLACK);
  headerBar("SUN & MOON");
  char b[32], r[10], s[10];
  if (wx.ok) {
    fmtT(wx.dRise[0], r, sizeof(r)); fmtT(wx.dSet[0], s, sizeof(s));
    tft.fillCircle(40, 58, 12, C_YELLOW);
    tft.setTextSize(1); tft.setTextColor(C_GRAY, C_BLACK);
    tft.setCursor(68, 38); tft.print("SUNRISE"); tft.setCursor(150, 38); tft.print("SUNSET");
    tft.setTextSize(2); tft.setTextColor(C_WHITE, C_BLACK);
    tft.setCursor(68, 50); tft.print(r); tft.setCursor(150, 50); tft.print(s);
    long len = (long)(wx.dSet[0] - wx.dRise[0]), len2 = (long)(wx.dSet[1] - wx.dRise[1]);
    snprintf(b, sizeof(b), "Daylight %ldh %02ldm", len / 3600, (len / 60) % 60);
    centerText(b, 84, 2, C_YELLOW, C_BLACK);
    long dm = (len2 - len) / 60;
    if (dm > 0) snprintf(b, sizeof(b), "Tomorrow %ld min longer", dm);
    else if (dm < 0) snprintf(b, sizeof(b), "Tomorrow %ld min shorter", -dm);
    else strlcpy(b, "Tomorrow about the same", sizeof(b));
    centerText(b, 106, 1, C_GRAY, C_BLACK);
  }
  tft.drawFastHLine(8, 124, SCREEN_W - 16, C_DKGRAY);
  // the moon, big
  drawMoon(SCREEN_W / 2, 182, 42, C_BLACK);
  float p = moonAge();
  int lit = (int)lroundf((1 - cosf(p * 2 * PI)) * 50);
  centerText(moonName(), 236, 2, C_WHITE, C_BLACK);
  snprintf(b, sizeof(b), "%d%% lit", lit);
  centerText(b, 258, 1, C_GRAY, C_BLACK);
  float toFull = (p <= 0.5f ? 0.5f - p : 1.5f - p) * 29.53f;
  int df = (int)lroundf(toFull);
  if (df == 0 || df == 30) strlcpy(b, "Full moon tonight", sizeof(b));
  else snprintf(b, sizeof(b), "Full moon in %d day%s", df, df == 1 ? "" : "s");
  centerText(b, 274, 1, C_LGREEN, C_BLACK);
  drawBar();
}

// ---------------- page order (same as Weather Recon) ----------------
void drawPage() {
  switch (page) {
    case PG_MAIN:     drawMain(); break;
    case PG_FORECAST: drawForecast(); break;
    case PG_ALERTS:   drawAlerts(); break;
    case PG_HOURS:    drawHours(); break;
    case PG_WIND:     drawWind(); break;
    case PG_SUN:      drawSunMoon(); break;
    case PG_OUTSIDE:  drawBike(); break;
    default:          drawSettings(); break;
  }
}
