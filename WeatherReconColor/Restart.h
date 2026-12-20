#pragma once
// =====================================================================
//  Restart.h  -  RESTART CATCHER
//  Every boot checks WHY it started. A surprise restart
//  (crash or watchdog) is counted and kept in EEPROM, so it survives the
//  restart, and shows in tiny orange text on the right of the bottom bar:
//     "R1 CRASH 1826"  = 1 surprise restart, last one a crash, at 1826
//  Plugging in, the RESET button and uploads are NOT counted.
//  Hold the bottom bar 3 s = clear the count.
//  Weather Recon Color v1.0  -  by Squirrel Hunter XP
// =====================================================================

#define RST_ADDR  40
#define RST_MAGIC 0x5E57

struct RstLog {
  uint16_t magic;
  uint16_t count;        // surprise restarts since last clear
  uint8_t  reason;       // last surprise reason (core numbers)
  uint8_t  stamped;      // 1 = 'when' holds the real time
  uint16_t exccause;     // crash cause number (for bug reports)
  uint32_t epc1;         // crash address (for bug reports)
  uint32_t when;         // time of the last surprise restart
  uint8_t  planned;      // 1 = the board restarted itself on purpose (setup, town change)
};
RstLog rlog;
bool rstStampDue = false;

const char* rstName(uint8_t r) {
  switch (r) {
    case REASON_DEFAULT_RST:      return "POWER";     // plugged in / power blip
    case REASON_WDT_RST:          return "HWDT";      // hardware watchdog (froze hard)
    case REASON_EXCEPTION_RST:    return "CRASH";     // code crash
    case REASON_SOFT_WDT_RST:     return "WDT";       // software watchdog (stuck loop)
    case REASON_SOFT_RESTART:     return "SOFT";      // restart called in code
    case REASON_DEEP_SLEEP_AWAKE: return "WAKE";
    case REASON_EXT_SYS_RST:      return "RESET";     // RESET button / upload
  }
  return "?";
}
bool rstSurprise(uint8_t r) {
  return r == REASON_WDT_RST || r == REASON_EXCEPTION_RST ||
         r == REASON_SOFT_WDT_RST || r == REASON_SOFT_RESTART;
}

void rstSave() { EEPROM.put(RST_ADDR, rlog); EEPROM.commit(); }

// call in setup(), after EEPROM.begin()
void rstBoot() {
  EEPROM.get(RST_ADDR, rlog);
  if (rlog.magic != RST_MAGIC) { memset(&rlog, 0, sizeof(rlog)); rlog.magic = RST_MAGIC; rstSave(); }
  rst_info* ri = ESP.getResetInfoPtr();
  uint8_t r = ri->reason;
  repf("Restart catcher: this boot = %s (%u)", rstName(r), r);
  bool planned = rlog.planned == 1;
  if (rlog.planned) { rlog.planned = 0; rstSave(); }
  if (planned && r == REASON_SOFT_RESTART) rep("Restart catcher: planned restart, not counted");
  else if (rstSurprise(r)) {
    rlog.count++;
    rlog.reason = r;
    rlog.exccause = ri->exccause;
    rlog.epc1 = ri->epc1;
    rlog.stamped = 0; rlog.when = 0;
    rstSave();
    rstStampDue = true;             // the clock isn't set yet; stamp it once it is
    repf("SURPRISE RESTART #%u: %s  exccause %u  epc1 0x%08X  epc2 0x%08X  epc3 0x%08X  excvaddr 0x%08X",
         rlog.count, rstName(r), ri->exccause, ri->epc1, ri->epc2, ri->epc3, ri->excvaddr);
  }
  if (rlog.count) repf("Surprise restarts so far: %u (last: %s)", rlog.count, rstName(rlog.reason));
}

// call when the clock is good
void rstStamp() {
  if (!rstStampDue || time(nullptr) < 1700000000) return;
  rlog.when = (uint32_t)time(nullptr); rlog.stamped = 1; rstSave();
  rstStampDue = false;
  time_t w = rlog.when; struct tm* t = localtime(&w);
  repf("Surprise restart stamped at %02d%02d", t->tm_hour, t->tm_min);
}

// restart on purpose (not counted by the restart catcher)
void plannedRestart() { rlog.planned = 1; rstSave(); delay(100); ESP.restart(); }

void rstClear() { uint16_t m = rlog.magic; memset(&rlog, 0, sizeof(rlog)); rlog.magic = m; rstSave(); rep("Restart count cleared"); }

// tiny bottom-bar note, empty when there were no surprise restarts
bool restartNote(char* b, int n) {
  if (!rlog.count) { b[0] = 0; return false; }
  if (rlog.stamped) {
    time_t w = rlog.when; struct tm* t = localtime(&w);
    snprintf(b, n, "R%u %s %02d%02d", rlog.count, rstName(rlog.reason), t->tm_hour, t->tm_min);
  } else snprintf(b, n, "R%u %s", rlog.count, rstName(rlog.reason));
  return true;
}
