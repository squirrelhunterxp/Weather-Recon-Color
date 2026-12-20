#pragma once
// =====================================================================
//  Calc.h  -  worked out on the board (no download): hour index, rain/snow
//  countdown, tomorrow vs today, outside window, moon, US federal
//  holidays.   Weather Recon Color v1.0  -  by Squirrel Hunter XP
// =====================================================================

int nowIdx() {                          // hour index of "now" in wx.hT[]
  if (!wx.ok) return 0;
  int d = (int)((long)(time(nullptr) - wx.h0) / 3600);
  return constrain(d, 0, HRS - 1);
}
int dayStart(int d) {                   // hour index where day d starts
  if (!wx.ok || d >= DAYS) return HRS;
  int h = (int)((long)(wx.dTime[d] - wx.h0) / 3600);
  return constrain(h, 0, HRS);
}
int maxGustNext(int hours) {
  int i0 = nowIdx(), g = 0;
  for (int i = i0; i < i0 + hours && i < HRS; i++) g = max(g, (int)wx.hGust[i]);
  return g;
}

// ---------------- weather words ----------------
bool isSnowCode(int c) { return (c >= 71 && c <= 77) || c == 85 || c == 86; }
bool isRainCode(int c) { return (c >= 51 && c <= 67) || (c >= 80 && c <= 82) || c >= 95; }
const char* wxText(int c) {
  if (c == 0) return "Clear"; if (c == 1) return "Mostly clear";
  if (c == 2) return "Partly cloudy"; if (c == 3) return "Cloudy";
  if (c == 45 || c == 48) return "Fog";
  if (c >= 51 && c <= 55) return "Drizzle"; if (c == 56 || c == 57) return "Freezing drizzle";
  if (c >= 61 && c <= 65) return "Rain"; if (c == 66 || c == 67) return "Freezing rain";
  if (c >= 71 && c <= 75) return "Snow"; if (c == 77) return "Snow grains";
  if (c >= 80 && c <= 82) return "Rain showers"; if (c == 85 || c == 86) return "Snow showers";
  if (c >= 95) return "Thunderstorm";
  return "";
}

// ---------------- rain/snow in the next 6 hours ----------------
// fills txt ("Snow in 3h 20m", "Rain now") and returns 0 none, 1 rain, 2 snow, 3 mix
int precipSoon(char* txt, int n) {
  txt[0] = 0;
  if (!wx.ok) return 0;
  int i0 = nowIdx();
  time_t now = time(nullptr);
  for (int i = i0; i <= i0 + 6 && i < HRS; i++) {
    bool wet = wx.hPr[i] >= 10 || wx.hSnow[i] > 0;
    if (!wet) continue;
    bool sn = wx.hSnow[i] > 0 || isSnowCode(wx.hCode[i]);
    bool rn = isRainCode(wx.hCode[i]) || (wx.hPr[i] >= 10 && wx.hSnow[i] == 0);
    int kind = sn && rn ? 3 : sn ? 2 : 1;
    const char* w = kind == 3 ? "Mix" : kind == 2 ? "Snow" : "Rain";
    long mins = (long)(wx.h0 + (time_t)i * 3600 - now) / 60;
    if (i == i0 || mins <= 0) snprintf(txt, n, "%s now", w);
    else if (mins < 60) snprintf(txt, n, "%s in %ldm", w, mins);
    else snprintf(txt, n, "%s in %ldh %02ldm", w, mins / 60, mins % 60);
    return kind;
  }
  return 0;
}

// ---------------- tomorrow vs today ----------------
void tomorrowLine(char* txt, int n) {
  if (!wx.ok) { snprintf(txt, n, "Tomorrow: no data"); return; }
  int dT = wx.dMax[1] - wx.dMax[0];
  int g0 = 0, g1 = 0, pr1 = 0, sn1 = 0;
  for (int i = dayStart(0); i < dayStart(1); i++) g0 = max(g0, (int)wx.hGust[i]);
  for (int i = dayStart(1); i < dayStart(2); i++) { g1 = max(g1, (int)wx.hGust[i]); pr1 += wx.hPr[i]; sn1 += wx.hSnow[i]; }
  char parts[64] = "";
  auto add = [&](const char* w) { if (parts[0]) strlcat(parts, ", ", sizeof(parts)); strlcat(parts, w, sizeof(parts)); };
  if (dT >= 5) add("warmer"); else if (dT <= -5) add("colder");
  if (g1 - g0 >= 8) add("windier"); else if (g0 - g1 >= 8) add("calmer");
  if (sn1 > 0) add("snow"); else if (pr1 >= 100) add("rain");
  if (!parts[0]) strlcpy(parts, "about the same", sizeof(parts));
  snprintf(txt, n, "Tomorrow: %s", parts);
}

// ---------------- outside window (the activity picked in setup) ----------------
struct Ride { bool any; int startH, endH; int maxT, maxG; bool openNow; const char* why; };
bool goodHour(int i) {
  return wx.hDay[i] && wx.hT[i] >= cfg.tMin && wx.hT[i] < cfg.tMax && wx.hGust[i] < cfg.gust &&
         wx.hPr[i] < RIDE_PR100 && wx.hPop[i] < RIDE_POP;
}
Ride rideFor(int d) {
  Ride r = {false, 0, 0, -99, 0, false, ""};
  if (!wx.ok) { r.why = "NO DATA"; return r; }
  int a = dayStart(d), b = dayStart(d + 1);
  if (d == 0) a = max(a, nowIdx());
  int cold = 0, hot = 0, wind = 0, wet = 0, daylight = 0;
  int runStart = -1;
  for (int i = a; i <= b && i < HRS; i++) {
    bool g = i < b && goodHour(i);
    if (i < b && wx.hDay[i]) {
      daylight++;
      if (wx.hT[i] < cfg.tMin) cold++;
      if (wx.hT[i] >= cfg.tMax) hot++;
      if (wx.hGust[i] >= cfg.gust) wind++;
      if (wx.hPr[i] >= RIDE_PR100 || wx.hPop[i] >= RIDE_POP) wet++;
    }
    if (g && runStart < 0) runStart = i;
    if (!g && runStart >= 0) {
      if (i - runStart >= cfg.hours && !r.any) {
        r.any = true; r.startH = runStart; r.endH = i;
        for (int k = runStart; k < i; k++) { r.maxT = max(r.maxT, (int)wx.hT[k]); r.maxG = max(r.maxG, (int)wx.hGust[k]); }
      }
      runStart = -1;
    }
  }
  if (r.any) { r.openNow = (d == 0 && r.startH <= nowIdx()); return r; }
  if (daylight == 0) { r.why = d == 0 ? "DARK" : "NO DATA"; return r; }
  int m = max(max(cold, hot), max(wind, wet));
  r.why = m == wet ? "RAIN" : m == cold ? "COLD" : m == wind ? "WINDY" : "HOT";
  return r;
}
int hourOfIdx(int i) {                  // local clock hour of hour index i
  if (demoOn) return i % 24;            // the demo reel pretends it is 1300
  time_t t = wx.h0 + (time_t)i * 3600;
  return localtime(&t)->tm_hour;
}
const char* DOW3[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
const char* DOW1[] = {"S", "M", "T", "W", "T", "F", "S"};
int dowOfDay(int d) { time_t t = wx.dTime[d] + 6 * 3600; return localtime(&t)->tm_wday; }

// ---------------- moon (worked out from the date) ----------------
const char* moonName() {
  double days = ((double)time(nullptr) - 947182440.0) / 86400.0;   // new moon 2000-01-06 18:14 UTC
  double age = fmod(days, 29.530588853); if (age < 0) age += 29.530588853;
  int k = (int)floor(age / 29.530588853 * 8 + 0.5) % 8;
  const char* N[] = {"New moon", "Waxing crescent", "First quarter", "Waxing gibbous",
                     "Full moon", "Waning gibbous", "Last quarter", "Waning crescent"};
  return N[k];
}

// ---------------- US federal holidays ----------------
int dowOf(int y, int m, int d) {         // 0 = Sunday
  static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (m < 3) y -= 1;
  return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}
int nthDow(int y, int m, int dow, int n) {   // n-th dow of the month (n=-1 = last)
  if (n > 0) { int first = dowOf(y, m, 1); return 1 + (dow - first + 7) % 7 + (n - 1) * 7; }
  int dim = (m == 2) ? 28 : (m == 4 || m == 6 || m == 9 || m == 11) ? 30 : 31;
  int last = dowOf(y, m, dim); return dim - (last - dow + 7) % 7;
}
const char* holiday(int y, int m, int d) {
  if (m == 1 && d == 1) return "New Year's Day";
  if (m == 1 && d == nthDow(y, 1, 1, 3)) return "Martin Luther King Day";
  if (m == 2 && d == nthDow(y, 2, 1, 3)) return "Washington's Birthday";
  if (m == 5 && d == nthDow(y, 5, 1, -1)) return "Memorial Day";
  if (m == 6 && d == 19) return "Juneteenth";
  if (m == 7 && d == 4) return "Independence Day";
  if (m == 9 && d == nthDow(y, 9, 1, 1)) return "Labor Day";
  if (m == 10 && d == nthDow(y, 10, 1, 2)) return "Columbus Day";
  if (m == 11 && d == 11) return "Veterans Day";
  if (m == 11 && d == nthDow(y, 11, 4, 4)) return "Thanksgiving";
  if (m == 12 && d == 25) return "Christmas Day";
  return nullptr;
}
// "Today: Veterans Day" / "Tomorrow: Christmas Day", or empty
void holidayLine(char* txt, int n) {
  txt[0] = 0;
  if (!timeOk() || !isUS()) return;      // US federal holidays only
  time_t t = time(nullptr);
  struct tm a = *localtime(&t);
  const char* h = holiday(a.tm_year + 1900, a.tm_mon + 1, a.tm_mday);
  if (h) { snprintf(txt, n, "Today: %s", h); return; }
  t += 86400;
  struct tm b = *localtime(&t);
  h = holiday(b.tm_year + 1900, b.tm_mon + 1, b.tm_mday);
  if (h) snprintf(txt, n, "Tomorrow: %s", h);
}

// clock words for a time; in the demo, counted from its made-up midnight
void fmtT(time_t t, char* b, int n) {
  if (demoOn) {                        // demo: times count from its made-up midnight
    long s = (long)(t - wx.h0); s = ((s % 86400) + 86400) % 86400;
    fmtHM(s / 3600, (s / 60) % 60, b, n); return;
  }
  struct tm* l = localtime(&t); fmtHM(l->tm_hour, l->tm_min, b, n);
}
