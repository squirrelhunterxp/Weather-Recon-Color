#pragma once
// =====================================================================
//  Net.h  -  Wi-Fi, time, and the 3 downloads ):
//  Open-Meteo weather (plain http, small memory),
//  NWS alerts (US), Fort Drum post status page (switch, OFF to start).
//  Weather Recon Color v1.0  -  by Squirrel Hunter XP
// =====================================================================

// ---------------- data ----------------
#define HRS 144                       // 6 days of hours
#define DAYS 6
struct WxData {
  bool ok; time_t at;
  float tNow; int hum, code, wind, gust, isDay, windDir;
  time_t h0;                          // time of hour 0 (local midnight today)
  int8_t  hT[HRS]; uint8_t hGust[HRS], hPop[HRS], hSnow[HRS], hCode[HRS], hDay[HRS];
  uint16_t hPr[HRS];                  // precip mm x100
  uint8_t hSnowD[HRS];                // snow on the ground, cm
  int8_t dMax[DAYS], dMin[DAYS];
  time_t dTime[DAYS], dRise[DAYS], dSet[DAYS];
  uint8_t dCode[DAYS], dPop[DAYS], dGust[DAYS];
};
WxData wx, wxNew;

struct AlertData { bool ok; time_t at; int level; int count; bool major; char name[48]; time_t ends; };
AlertData al = {false, 0, 0, 0, false, "", 0};

struct DrumData { bool ok; time_t at; uint8_t roads, order; char text[44]; };
DrumData dr = {false, 0, 0, 0, ""};

// ---------------- Wi-Fi ----------------
char ssid[40] = "";
uint32_t offlineSince = 0;            // millis when Wi-Fi went away (0 = online)

bool wifiStart() {                    // joins the Wi-Fi saved by setup
  if (!cfg.ok || !cfg.ssid[0]) return false;
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  strlcpy(ssid, cfg.ssid, sizeof(ssid));
  uint32_t t0 = millis();
  WiFi.begin(cfg.ssid, cfg.pass[0] ? cfg.pass : nullptr);
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 25000) { delay(100); yield(); }
  bool ok = WiFi.status() == WL_CONNECTED;
  repf("Wi-Fi %s in %lu ms (%d dBm)", ok ? "joined" : "FAILED", (unsigned long)(millis() - t0), WiFi.RSSI());
  return ok;
}

bool timeOk() { return time(nullptr) > 1700000000; }

// ---------------- little stream readers ----------------
// read one array value: number, or null -> NAN. Stops after ',' or ']'.
// returns false at the end of the array
bool readVal(Stream& s, float& v, bool& last) {
  char b[16]; int n = 0;
  uint32_t t0 = millis();
  while (millis() - t0 < 5000) {
    int c = s.read();
    if (c < 0) { delay(1); continue; }
    if (c == '[' || c == ' ') continue;
    if (c == ',' || c == ']') {
      b[n] = 0;
      v = (n == 0 || b[0] == 'n') ? NAN : atof(b);
      last = (c == ']');
      return n > 0;
    }
    if (n < 15) b[n++] = (char)c;
  }
  last = true;
  return false;
}
// find "key":[ and read up to max values into out (as float)
int readArr(Stream& s, const char* key, float* out, int max) {
  char pat[40]; snprintf(pat, sizeof(pat), "\"%s\":[", key);
  if (!s.find(pat)) return -1;
  int n = 0; bool last = false; float v;
  while (!last) {
    if (!readVal(s, v, last)) break;
    if (n < max) out[n] = v;
    n++;
  }
  return n;
}
bool readNum(Stream& s, const char* key, float& v) {
  char pat[40]; snprintf(pat, sizeof(pat), "\"%s\":", key);
  if (!s.find(pat)) return false;
  v = s.parseFloat();
  return true;
}

// ---------------- download addresses (made from the saved town) ----------------
char wxUrl[620], nwsUrl[96];
void urlEnc(const char* in, char* out, size_t n) {
  static const char* hex = "0123456789ABCDEF";
  size_t o = 0;
  for (; *in && o + 4 < n; in++) {
    uint8_t c = (uint8_t)*in;
    if (isalnum(c) || c == '-' || c == '.' || c == '_') out[o++] = (char)c;
    else { out[o++] = '%'; out[o++] = hex[c >> 4]; out[o++] = hex[c & 15]; }
  }
  out[o] = 0;
}
void buildUrls() {
  char tzq[64]; urlEnc(cfg.tzName[0] ? cfg.tzName : "auto", tzq, sizeof(tzq));
  snprintf(wxUrl, sizeof(wxUrl),
    "http://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
    "&current=temperature_2m,relative_humidity_2m,weather_code,wind_speed_10m,wind_gusts_10m,is_day,wind_direction_10m"
    "&hourly=temperature_2m,precipitation,precipitation_probability,snowfall,wind_gusts_10m,weather_code,is_day,snow_depth"
    "&daily=temperature_2m_max,temperature_2m_min,sunrise,sunset,weather_code,precipitation_probability_max,wind_gusts_10m_max"
    "&temperature_unit=fahrenheit&wind_speed_unit=mph&timezone=%s&forecast_days=6&timeformat=unixtime",
    cfg.lat, cfg.lon, tzq);
  if (isUS()) snprintf(nwsUrl, sizeof(nwsUrl), "https://api.weather.gov/alerts/active?point=%.4f,%.4f", cfg.lat, cfg.lon);
  else nwsUrl[0] = 0;                 // NWS only covers the US
}

// ---------------- 1. Open-Meteo (plain http) ----------------
static float tmpA[HRS];
bool getWeather() {
  WiFiClient c;
  HTTPClient http;
  http.useHTTP10(true);
  http.setTimeout(12000);
  if (!http.begin(c, wxUrl)) return false;
  http.setUserAgent(NET_UA);
  int code = http.GET();
  if (code != 200) { repf("Weather: server said %d", code); http.end(); return false; }
  Stream& s = http.getStream();
  memset(&wxNew, 0, sizeof(wxNew));
  bool ok = true;
  float v;
  ok &= s.find("\"current\":{") != 0;
  ok = ok && readNum(s, "temperature_2m", wxNew.tNow);
  ok = ok && readNum(s, "relative_humidity_2m", v); wxNew.hum = (int)v;
  ok = ok && readNum(s, "weather_code", v); wxNew.code = (int)v;
  ok = ok && readNum(s, "wind_speed_10m", v); wxNew.wind = (int)lroundf(v);
  ok = ok && readNum(s, "wind_gusts_10m", v); wxNew.gust = (int)lroundf(v);
  ok = ok && readNum(s, "is_day", v); wxNew.isDay = (int)v;
  ok = ok && readNum(s, "wind_direction_10m", v); wxNew.windDir = (int)v;
  ok = ok && s.find("\"hourly\":{");
  int n = ok ? readArr(s, "time", tmpA, HRS) : -1;           // unixtime fits a float poorly:
  ok = ok && n > 0;                                         //   h0 is rebuilt below from daily time
  if (ok && readArr(s, "temperature_2m", tmpA, HRS) > 0)
    for (int i = 0; i < HRS; i++) wxNew.hT[i] = isnan(tmpA[i]) ? -99 : (int8_t)constrain((int)lroundf(tmpA[i]), -90, 120);
  else ok = false;
  if (ok && readArr(s, "precipitation", tmpA, HRS) > 0)
    for (int i = 0; i < HRS; i++) wxNew.hPr[i] = isnan(tmpA[i]) ? 0 : (uint16_t)lroundf(tmpA[i] * 100);
  else ok = false;
  if (ok && readArr(s, "precipitation_probability", tmpA, HRS) > 0)
    for (int i = 0; i < HRS; i++) wxNew.hPop[i] = isnan(tmpA[i]) ? 0 : (uint8_t)tmpA[i];
  else ok = false;
  if (ok && readArr(s, "snowfall", tmpA, HRS) > 0)
    for (int i = 0; i < HRS; i++) wxNew.hSnow[i] = isnan(tmpA[i]) ? 0 : (uint8_t)constrain((int)lroundf(tmpA[i] * 10), 0, 255);
  else ok = false;
  if (ok && readArr(s, "wind_gusts_10m", tmpA, HRS) > 0)
    for (int i = 0; i < HRS; i++) wxNew.hGust[i] = isnan(tmpA[i]) ? 0 : (uint8_t)constrain((int)lroundf(tmpA[i]), 0, 255);
  else ok = false;
  if (ok && readArr(s, "weather_code", tmpA, HRS) > 0)
    for (int i = 0; i < HRS; i++) wxNew.hCode[i] = isnan(tmpA[i]) ? 0 : (uint8_t)tmpA[i];
  else ok = false;
  if (ok && readArr(s, "is_day", tmpA, HRS) > 0)
    for (int i = 0; i < HRS; i++) wxNew.hDay[i] = isnan(tmpA[i]) ? 0 : (uint8_t)tmpA[i];
  else ok = false;
  if (ok && readArr(s, "snow_depth", tmpA, HRS) > 0)       // meters -> cm
    for (int i = 0; i < HRS; i++) wxNew.hSnowD[i] = isnan(tmpA[i]) ? 0 : (uint8_t)constrain((int)lroundf(tmpA[i] * 100), 0, 255);
  else ok = false;
  ok = ok && s.find("\"daily\":{");
  // daily times are whole numbers; read them as text so they stay exact
  if (ok) {
    const char* keys[] = {"time", "temperature_2m_max", "temperature_2m_min", "sunrise", "sunset",
                          "weather_code", "precipitation_probability_max", "wind_gusts_10m_max"};
    for (int k = 0; k < 8 && ok; k++) {
      char pat[40]; snprintf(pat, sizeof(pat), "\"%s\":[", keys[k]);
      if (!s.find(pat)) { ok = false; break; }
      for (int d = 0; d < DAYS; d++) {
        char b[16]; int m = 0; int c2;
        uint32_t t0 = millis();
        while (millis() - t0 < 5000) {
          c2 = s.read();
          if (c2 < 0) { delay(1); continue; }
          if (c2 == ',' || c2 == ']') break;
          if (m < 15) b[m++] = (char)c2;
        }
        b[m] = 0;
        long lv = atol(b); float fv = atof(b);
        if (k == 0) wxNew.dTime[d] = lv;
        if (k == 1) wxNew.dMax[d] = (int8_t)lroundf(fv);
        if (k == 2) wxNew.dMin[d] = (int8_t)lroundf(fv);
        if (k == 3) wxNew.dRise[d] = lv;
        if (k == 4) wxNew.dSet[d] = lv;
        if (k == 5) wxNew.dCode[d] = (uint8_t)lv;
        if (k == 6) wxNew.dPop[d] = (uint8_t)constrain((int)lroundf(fv), 0, 100);
        if (k == 7) wxNew.dGust[d] = (uint8_t)constrain((int)lroundf(fv), 0, 255);
        if (c2 == ']') break;
      }
    }
  }
  http.end();
  if (ok) {
    wxNew.h0 = wxNew.dTime[0];          // hour 0 = today's local midnight
    wxNew.ok = true;
    wxNew.at = time(nullptr);
    wx = wxNew;
  }
  repf("Weather: %s  %.1f F code %d gust %d  (free RAM %u)", ok ? "OK" : "FAIL", wxNew.tNow, wxNew.code, wxNew.gust, ESP.getFreeHeap());
  return ok;
}

// ---------------- 2. NWS alerts (lake/boat/beach ones skipped) ----------------
bool alertSkip(const char* e) {
  static const char* SKIP[] = {"Marine", "Small Craft", "Lakeshore", "Beach", "Rip Current", "Gale",
                               "Coastal", "Seas", "Low Water", "Brisk Wind", "Lake Wind"};
  for (auto s : SKIP) if (strstr(e, s)) return true;
  return false;
}
int alertLevelOf(const char* e) {
  if (strstr(e, "Tornado Warning") || strstr(e, "Extreme")) return 4;
  if (strstr(e, "Warning")) return 3;
  if (strstr(e, "Watch")) return 2;
  return 1;
}
// "major" = the big ones that flash the screen 
bool alertMajor(const char* e, int maxGust) {
  static const char* BIG[] = {"Tornado", "Blizzard", "Ice Storm", "Winter Storm", "Severe Thunderstorm",
                              "Flash Flood", "Extreme", "Hurricane"};
  for (auto s : BIG) if (strstr(e, s)) return true;
  if (strstr(e, "High Wind") && maxGust >= 50) return true;   // high wind only ~50 mph
  return false;
}
time_t parseIso(const char* t) {
  struct tm tmv = {}; int y, mo, d, h, mi;
  if (sscanf(t, "%d-%d-%dT%d:%d", &y, &mo, &d, &h, &mi) != 5) return 0;
  tmv.tm_year = y - 1900; tmv.tm_mon = mo - 1; tmv.tm_mday = d; tmv.tm_hour = h; tmv.tm_min = mi; tmv.tm_isdst = -1;
  return mktime(&tmv);                 // NWS gives local time for this area
}
int maxGustNext(int hours);           // in Calc.h

bool getAlerts() {
  if (!nwsUrl[0]) {                   // outside the US: no alerts
    memset(&al, 0, sizeof(al)); al.ok = true; al.at = time(nullptr); return true;
  }
  BearSSL::WiFiClientSecure c;
  c.setInsecure();
  HTTPClient http;
  http.useHTTP10(true);
  http.setTimeout(12000);
  if (!http.begin(c, nwsUrl)) return false;
  http.setUserAgent(NET_UA);
  http.addHeader("Accept", "application/geo+json");
  int code = http.GET();
  if (code != 200) { repf("Alerts: server said %d", code); http.end(); return false; }
  Stream& s = http.getStream();
  AlertData a = {true, time(nullptr), 0, 0, false, "", 0};
  int gust12 = maxGustNext(12);
  // each feature: ... "expires": "...", "ends": "..."|null, ... "event": "..."
  while (s.find("\"expires\": \"")) {
    char ex[32] = "", en[32] = "", ev[48] = "";
    size_t n = s.readBytesUntil('"', ex, sizeof(ex) - 1); ex[n] = 0;
    if (s.find("\"ends\": ")) {
      int c1 = s.peek();
      if (c1 == '"') { s.read(); n = s.readBytesUntil('"', en, sizeof(en) - 1); en[n] = 0; }
    }
    if (!s.find("\"event\": \"")) break;
    n = s.readBytesUntil('"', ev, sizeof(ev) - 1); ev[n] = 0;
    if (alertSkip(ev)) { repf("  alert skipped (lake/boat): %s", ev); continue; }
    a.count++;
    int lv = alertLevelOf(ev);
    repf("  alert: %s (level %d)", ev, lv);
    // same level: wind alerts win (this station is built around the wind)
    bool windBeats = lv == a.level && lv > 0 && strstr(ev, "Wind") && !strstr(a.name, "Wind");
    if (lv > a.level || windBeats) {
      a.level = lv;
      strlcpy(a.name, ev, sizeof(a.name));
      a.ends = parseIso(en[0] ? en : ex);
      a.major = alertMajor(ev, gust12);
    }
    if (a.count > 15) break;
  }
  http.end();
  al = a;
  repf("Alerts: %d active, top: %s (level %d, major %d)", al.count, al.name, al.level, al.major);
  return true;
}

// ---------------- 3. Fort Drum post status  ----------------
uint8_t colorWord(const char* p) {
  while (*p == ' ' || *p == ':') p++;
  if (!strncmp(p, "BLACK", 5)) return 3;
  if (!strncmp(p, "RED", 3)) return 2;
  if (!strncmp(p, "AMBER", 5)) return 1;
  return 0;
}
const char* ROADS[] = {"GREEN", "AMBER", "RED", "BLACK"};
#define DRUM_URL "https://home.army.mil/drum/about/post-status-weather-alert-messaging"
bool getDrum() {
  if (!cfg.drum) { dr.ok = false; dr.text[0] = 0; return true; }   // switch is OFF
  BearSSL::WiFiClientSecure c;
  c.setInsecure();
  HTTPClient http;
  http.useHTTP10(true);
  http.setTimeout(12000);
  if (!http.begin(c, DRUM_URL)) return false;
  http.setUserAgent("Mozilla/5.0 (Weather Recon Color)");
  int code = http.GET();
  if (code != 200) { repf("Fort Drum: server said %d", code); http.end(); dr.ok = false; return false; }
  WiFiClient* st = http.getStreamPtr();
  const int TXT_N = 1600;
  char* txt = (char*)malloc(TXT_N);                 // borrowed only while reading
  if (!txt) { http.end(); dr.ok = false; return false; }
  txt[0] = 0; int n = 0; bool inTag = false, found = false; char win[24] = ""; int wl = 0;
  uint32_t t0 = millis();
  while ((http.connected() || st->available()) && millis() - t0 < 15000 && n < TXT_N - 1) {
    int ch = st->read();
    if (ch < 0) { delay(5); continue; }
    if (ch == '<') { inTag = true; continue; }
    if (ch == '>') { inTag = false; ch = ' '; }
    if (inTag) continue;
    if (ch == '\n' || ch == '\r' || ch == '\t') ch = ' ';
    if (!found) {
      if (wl < 23) win[wl++] = (char)ch; else { memmove(win, win + 1, 22); win[22] = (char)ch; }
      win[wl] = 0;
      if (strstr(win, "Installation Status")) found = true;
      continue;
    }
    if (ch == ' ' && n && txt[n - 1] == ' ') continue;
    txt[n++] = (char)toupper(ch);
    txt[n] = 0;
    if (n > 40 && strstr(txt + n - 40, "GARRISON COMMANDER MAY ISSUE")) break;
  }
  http.end();
  if (!found) { free(txt); rep("Fort Drum: status part not found"); dr.ok = false; return false; }
  DrumData d = {true, time(nullptr), 0, 0, ""};
  const char* p;
  if ((p = strstr(txt, "CANTONMENT"))) { p = strchr(p, ':'); if (p) d.roads = max(d.roads, colorWord(p + 1)); }
  if ((p = strstr(txt, "RANGE:"))) d.roads = max(d.roads, colorWord(p + 6));
  if (strstr(txt, "DO NOT REPORT")) d.order = 2;
  else if (strstr(txt, "DELAYED REPORTING")) d.order = 1;
  else if (strstr(txt, "EARLY RELEASE")) d.order = 3;
  if (d.order == 2) strlcpy(d.text, "FT DRUM: DO NOT REPORT", sizeof(d.text));
  else if (d.order == 1) strlcpy(d.text, "FT DRUM: DELAYED REPORTING", sizeof(d.text));
  else if (d.order == 3) strlcpy(d.text, "FT DRUM: EARLY RELEASE", sizeof(d.text));
  else if (d.roads) snprintf(d.text, sizeof(d.text), "FT DRUM ROADS: %s", ROADS[d.roads]);
  free(txt);
  dr = d;
  repf("Fort Drum: %s", dr.text[0] ? dr.text : "Normal");
  return true;
}
