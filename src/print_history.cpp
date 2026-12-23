#include "print_history.h"
#include "config.h"
#include "settings.h"
#include "hms_lookup.h"
#include <Preferences.h>
#include <time.h>

static const char* NS = "bh_hist";
static PrintRec    recs[HISTORY_MAX];
static uint8_t     count = 0;
static PrintTotals totals = {};

struct Track {
  bool     open;          // a job is running (or was, when the link dropped)
  uint32_t startMs;       // 0 = start not observed
  uint32_t closeMs;       // end seen, waiting for the cancel code; 0 = none
  uint32_t endEpoch, durMs;
  uint8_t  endState;
  bool     canceled;
  char     name[40];
};
static Track trk[MAX_ACTIVE_PRINTERS];

void historyInit() {
  Preferences p;
  if (!p.begin(NS, true)) return;
  const size_t len = p.getBytesLength("recs");
  if (len && len % sizeof(PrintRec) == 0 && len <= sizeof(recs)) {
    p.getBytes("recs", recs, len);
    count = len / sizeof(PrintRec);
    for (uint8_t i = 0; i < count; i++) recs[i].name[sizeof(recs[i].name) - 1] = '\0';
  }
  if (p.getBytesLength("tot") == sizeof(totals)) p.getBytes("tot", &totals, sizeof(totals));
  p.end();
}

static void save() {
  Preferences p;
  if (!p.begin(NS, false)) return;
  if (count) p.putBytes("recs", recs, count * sizeof(PrintRec)); else p.remove("recs");
  p.putBytes("tot", &totals, sizeof(totals));
  p.end();
}

// Cut on a UTF-8 character boundary.
static void copyName(char* dst, size_t n, const char* src) {
  strlcpy(dst, src ? src : "", n);
  size_t l = strlen(dst);
  if (l + 1 < n) return;
  while (l && ((uint8_t)dst[l - 1] & 0xC0) == 0x80) l--;
  if (l && ((uint8_t)dst[l - 1] & 0x80)) l--;
  dst[l] = '\0';
}

static void commit(uint8_t slot, Track& t) {
  PrintRec r = {};
  r.end = t.endEpoch;
  const uint32_t m = (t.durMs + 30000UL) / 60000UL;
  r.minutes = t.startMs ? (uint16_t)(m > 65535UL ? 65535UL : (m ? m : 1)) : 0;
  r.result = t.endState == GCODE_FINISH ? PR_OK : t.canceled ? PR_CANCELED : PR_FAILED;
  r.slot = slot;
  strlcpy(r.name, t.name, sizeof(r.name));
  memmove(recs + 1, recs, sizeof(PrintRec) * (HISTORY_MAX - 1));
  recs[0] = r;
  if (count < HISTORY_MAX) count++;
  if (r.result == PR_OK) totals.ok++; else if (r.result == PR_FAILED) totals.failed++; else totals.canceled++;
  totals.minutes += r.minutes;
  t = Track{};
  save();
}

void historyTick(uint8_t slot, const BambuState& s, PrinterGcodeState prev) {
  if (slot >= MAX_ACTIVE_PRINTERS) return;
  Track& t = trk[slot];
  const uint32_t now = millis();
  const bool printing = isPrintingGcodeState(s.gcodeStateId);

  if (t.closeMs) {
    // The cancel code may arrive after the FAILED state: give it 3 s.
    if (printerWasCanceled(s)) t.canceled = true;
    if (printing || now - t.closeMs >= 3000UL) commit(slot, t);
    else return;
  }
  if (printing) {
    if (isCalibrationPrint(s)) { t.open = false; return; }
    const char* job = jobDisplayName(s);
    char nm[sizeof(t.name)];
    copyName(nm, sizeof(nm), job);
    // The name can lag behind the start: within two minutes a new one is just
    // the right name arriving. Later it means another job ran in the meantime.
    const bool other = t.open && nm[0] && t.name[0] && strcmp(nm, t.name) != 0 &&
                       (!t.startMs || now - t.startMs > 120000UL);
    if (!t.open || other) {
      t = Track{};
      t.open = true;
      // First sight of a running job (boot, reconnect) has no known start.
      if (prev != GCODE_UNKNOWN && !isPrintingGcodeState(prev)) t.startMs = now ? now : 1;
    }
    if (nm[0]) strlcpy(t.name, nm, sizeof(t.name));
  } else if (t.open && (s.gcodeStateId == GCODE_FINISH || s.gcodeStateId == GCODE_FAILED)) {
    const time_t e = time(nullptr);
    t.endEpoch = e > (time_t)NTP_SYNCED_EPOCH ? (uint32_t)e : 0;
    t.durMs = t.startMs ? now - t.startMs : 0;
    t.endState = s.gcodeStateId;
    t.closeMs = now ? now : 1;
  } else if (t.open && s.gcodeStateId == GCODE_IDLE) {
    t = Track{};      // ended unseen, result unknown
  }
}

uint8_t historyCount() { return count; }
const PrintRec& historyAt(uint8_t i) { return recs[i < HISTORY_MAX ? i : 0]; }
const PrintTotals& historyTotals() { return totals; }

uint16_t historyLastDuration(uint8_t slot) {
  if (slot < MAX_ACTIVE_PRINTERS && trk[slot].closeMs) return trk[slot].durMs / 60000UL;
  for (uint8_t i = 0; i < count; i++)
    if (recs[i].slot == slot) return recs[i].result == PR_OK ? recs[i].minutes : 0;
  return 0;
}

void historyClear() {
  count = 0;
  memset(recs, 0, sizeof(recs));
  totals = PrintTotals{};
  save();
}
