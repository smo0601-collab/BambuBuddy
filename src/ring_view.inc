// ---------------------------------------------------------------------------
//  "Ring" screens (BH_SIMPLE_VIEW, cardStyle == 2): print, ready, finished.
//  Included once by display_ui.cpp; also compiled natively by the preview test.
//
//  Drawn straight to the panel without a frame buffer. Nothing is cleared
//  before it is repainted: the ring is written row by row with its final,
//  anti-aliased colours, and text uses an opaque background plus padding.
// ---------------------------------------------------------------------------
enum RvKind : uint8_t { RV_PRINT = 0, RV_READY = 1, RV_DONE = 2 };

struct RvGeo {
  int16_t W, H, cx, cy;
  int16_t jobX, jobY, jobW;          // centre of the job / stage line
  int16_t amsX, amsY, barW, barH, gap;
  int16_t t1X, t1Y, t2X, t2Y;        // centres of the nozzle / bed cells
};
static const int16_t RV_RO = 82, RV_RI = 68;

static RvGeo rvGeo(bool land) {
  if (land) return { 320, 240, 94, 135,  256, 62, 118,  256, 98, 20, 16, 9,  256, 152, 256, 196 };
  return           { 240, 320, 120, 122, 120, 221, 224, 120, 252, 30, 16, 10, 60, 300, 180, 300 };
}

static uint32_t rvStrHash(const char* s, uint32_t h = 2166136261u) {
  while (s && *s) h = (h ^ (uint8_t)*s++) * 16777619u;
  return h;
}

static inline uint16_t rvMix(uint16_t a, uint16_t b, float t) {   // a -> b
  if (t <= 0.0f) return a;
  if (t >= 1.0f) return b;
  const int k = (int)(t * 32.0f + 0.5f);
  const int r = (a >> 11) + ((((int)(b >> 11) - (int)(a >> 11)) * k) >> 5);
  const int g = ((a >> 5) & 63) + ((((int)((b >> 5) & 63) - (int)((a >> 5) & 63)) * k) >> 5);
  const int l = (a & 31) + ((((int)(b & 31) - (int)(a & 31)) * k) >> 5);
  return (uint16_t)((r << 11) | (g << 5) | l);
}
static inline float rvSat(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }

// Whole ring, anti-aliased, round caps. Only the band is written, so the text
// inside and the pixels outside stay untouched.
static void rvDrawRing(int16_t cx, int16_t cy, uint8_t pct, uint16_t arc, uint16_t track, uint16_t bg) {
  const float rm = (RV_RO + RV_RI) * 0.5f, cap = (RV_RO - RV_RI) * 0.5f;
  const float th = pct * 0.0628318531f;               // clockwise from 12 o'clock
  const float ex = sinf(th), ey = -cosf(th);          // end direction, screen coordinates
  const float cxE = ex * rm, cyE = ey * rm;
  static lgfx::rgb565_t line[RV_RO + 2];              // one half row at most

  tft.startWrite();
  for (int16_t y = -RV_RO - 1; y <= RV_RO + 1; y++) {
    const float o2 = (RV_RO + 1.0f) * (RV_RO + 1.0f) - (float)y * y;
    if (o2 <= 0.0f) continue;
    const int16_t xo = (int16_t)sqrtf(o2);
    const float i2 = (RV_RI - 1.0f) * (RV_RI - 1.0f) - (float)y * y;
    const int16_t xi = i2 > 0.0f ? (int16_t)sqrtf(i2) : 0;
    for (uint8_t side = 0; side < 2; side++) {
      const int16_t xa = side ? xi : -xo, xb = side ? xo : (xi ? -xi : -1);
      int16_t n = 0;
      for (int16_t x = xa; x <= xb; x++) {
        const float d = sqrtf((float)x * x + (float)y * y);
        const float ring = rvSat(RV_RO + 0.5f - d) * rvSat(d - RV_RI + 0.5f);
        float a = 0.0f;
        if (pct >= 100) a = ring;
        else if (pct > 0) {
          const float s0 = rvSat((float)x + 0.5f);                 // right of the 12 o'clock line
          const float s1 = rvSat(ey * x - ex * y + 0.5f);          // before the end line
          const float sec = pct <= 50 ? (s0 < s1 ? s0 : s1) : (s0 > s1 ? s0 : s1);
          a = ring * sec;
          const float d0 = sqrtf((float)x * x + (y + rm) * (y + rm));
          const float d1 = sqrtf((x - cxE) * (x - cxE) + (y - cyE) * (y - cyE));
          const float c0 = rvSat(cap + 0.5f - d0), c1 = rvSat(cap + 0.5f - d1);
          if (c0 > a) a = c0;
          if (c1 > a) a = c1;
        }
        line[n++] = lgfx::rgb565_t(rvMix(rvMix(bg, track, ring), arc, a));
      }
      if (n > 0) tft.pushImage(cx + xa, cy + y, n, 1, line);
    }
  }
  tft.endWrite();
}

// One centred line inside the ring. pad clears the previous, wider text.
static void rvLine(const char* txt, FontID font, int16_t x, int16_t y, int16_t pad,
                   uint16_t color, uint16_t bg, bool baseline = false) {
  setFont(tft, font);
  tft.setTextDatum(baseline ? lgfx::textdatum_t::baseline_center : lgfx::textdatum_t::top_center);
  tft.setTextColor(color, bg);
  tft.setTextPadding(pad);
  tft.drawString(txt[0] ? txt : " ", x, y);
  tft.setTextPadding(0);
}

static const char* rvStateWord(const BambuState& s) {
  const char* raw = stateBadgeText(s);
  if (raw != s.gcodeState) return raw;                 // ERR / ABBRUCH
  switch (s.gcodeStateId) {
    case GCODE_RUNNING: return "DRUCKT";
    case GCODE_PREPARE: return "STARTET";
    case GCODE_PAUSE:   return "PAUSE";
    case GCODE_FINISH:  return "FERTIG";
    case GCODE_FAILED:  return "FEHLER";
    case GCODE_IDLE:    return "BEREIT";
    default:            return s.connected ? "VERBUNDEN" : "OFFLINE";
  }
}

static int8_t rvAmsUnit(const AmsState& a) {
  if (!a.present || a.trayUnitCount == 0) return -1;
  if (a.activeTray < AMS_MAX_TRAYS) {
    const uint8_t u = a.activeTray / AMS_TRAYS_PER_UNIT;
    if (u < AMS_TRAY_UNITS && a.units[u].present) return (int8_t)u;
  }
  for (uint8_t i = 0; i < AMS_TRAY_UNITS && i < AMS_MAX_UNITS; i++)
    if (a.units[i].present && a.units[i].trayCount > 0) return (int8_t)i;
  return -1;
}

static void rvClock(char* out, size_t n, const struct tm& t) {
  if (netSettings.use24h) snprintf(out, n, "%02d:%02d", t.tm_hour, t.tm_min);
  else snprintf(out, n, "%d:%02d", t.tm_hour % 12 ? t.tm_hour % 12 : 12, t.tm_min);
}
static const char* const RV_WDAY[7] = { "So", "Mo", "Di", "Mi", "Do", "Fr", "Sa" };

// "17:45", or "Do 06:10" when the print ends on another day.
static void rvEta(char* out, size_t n, uint16_t remMin) {
  out[0] = '\0';
  const time_t now = time(nullptr);
  if (!remMin || now < (time_t)NTP_SYNCED_EPOCH) return;
  const time_t eta = now - now % 60 + (time_t)remMin * 60;
  struct tm tn, te;
  localtime_r(&now, &tn);
  localtime_r(&eta, &te);
  char c[8];
  rvClock(c, sizeof(c), te);
  if (tn.tm_yday != te.tm_yday) snprintf(out, n, "%s %s", RV_WDAY[te.tm_wday], c);
  else strlcpy(out, c, n);
}

static void rvDuration(char* out, size_t n, uint16_t m) {
  if (m >= 60) snprintf(out, n, "%uh %02um", m / 60, m % 60);
  else         snprintf(out, n, "%um", m);
}

static bool rvNear(uint16_t a, uint16_t b) {
  return abs((a >> 11) - (b >> 11)) <= 3 && abs(((a >> 5) & 63) - ((b >> 5) & 63)) <= 6 &&
         abs((a & 31) - (b & 31)) <= 3;
}

static void drawRingScreen(PrinterSlot& p, RvKind kind, bool full, bool land) {
  BambuState& s = p.state;
  const RvGeo g = rvGeo(land);
  const uint16_t bg = dispSettings.bgColor;
  struct Cache {
    uint32_t hdr, ring, mid, job, ams;
    int16_t  t[2];
    uint16_t tc[2];
    uint8_t  kindP1;
  };
  static Cache c;
  if (full) {
    tft.fillScreen(bg);
    memset(&c, 0, sizeof(c));
    c.t[0] = c.t[1] = -999;
  }
  bool dirty = false;

  const bool canceled = printerWasCanceled(s);
  const bool failed   = s.gcodeStateId == GCODE_FAILED && !canceled;
  const bool paused   = s.gcodeStateId == GCODE_PAUSE;
  // The print screen can stay up after the job (keepPrintScreen).
  if (kind == RV_PRINT) {
    if (s.gcodeStateId == GCODE_FINISH || s.gcodeStateId == GCODE_FAILED) kind = RV_DONE;
    else if (!isPrintingGcodeState(s.gcodeStateId)) kind = RV_READY;
  }

  // --- Header: printer name (left) + state pill (right) ---
  const char* name = p.config.name[0] ? p.config.name : "Drucker";
  const char* word = rvStateWord(s);
  const uint16_t pill = stateBadgeColor(s);
  const uint8_t dots = getActiveConnCount() > 1 ? (uint8_t)(rotState.displayIndex + 1) : 0;
  const uint32_t hdr = (rvStrHash(word, rvStrHash(name)) ^ ((uint32_t)pill << 8) ^ ((uint32_t)dots << 1)) | 1u;
  if (hdr != c.hdr) {
    c.hdr = hdr; dirty = true;
    tft.fillRect(0, 0, g.W, 34, bg);
    setFont(tft, FONT_CARD_LBL);
    const int16_t pw = tft.textWidth(word) + 16;
    tft.fillSmoothRoundRect(g.W - 8 - pw, 6, pw, 18, 9, pill);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(bg, pill);
    tft.drawString(word, g.W - 8 - pw / 2, 15);
    setFont(tft, FONT_BODY);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(dispSettings.printerNameColor, bg);
    char nb[40];
    tft.drawString(ellipsizeToWidth(tft, name, g.W - 36 - pw, nb, sizeof(nb)), 8, 15);
    if (dots) drawPrinterDots(g.cx, 30);
  }

  // --- Ring ---
  uint8_t pct = s.progress > 100 ? 100 : s.progress;
  uint16_t arc = dispSettings.progress.arc;
  if (paused)        arc = CLR_YELLOW;
  else if (failed)   arc = CLR_RED;
  else if (canceled) arc = CLR_YELLOW;
  if (kind == RV_READY) pct = 0;
  if (kind == RV_DONE && !failed && !canceled) { pct = 100; arc = dispSettings.finishColor; }
  const uint32_t ring = 0x80000000u | ((uint32_t)pct << 16) | arc;
  if (ring != c.ring) {
    c.ring = ring; dirty = true;
    rvDrawRing(g.cx, g.cy, pct, arc, dispSettings.trackColor, bg);
  }

  // --- Inside the ring: big number, line 1, line 2 ---
  char big[12], l1[24] = "", l2[24] = "";
  uint16_t bigC = dispSettings.progress.value, c1 = CLR_TEXT_DIM, c2 = CLR_TEXT_DIM;
  snprintf(big, sizeof(big), "%u%%", (unsigned)pct);
  if (kind == RV_READY) {
    const time_t now = time(nullptr);
    bigC = CLR_TEXT;
    if (now > (time_t)NTP_SYNCED_EPOCH) {
      struct tm t;
      localtime_r(&now, &t);
      rvClock(big, sizeof(big), t);
      snprintf(l2, sizeof(l2), "%s %d.%d.", RV_WDAY[t.tm_wday], t.tm_mday, t.tm_mon + 1);
    } else strlcpy(big, "--:--", sizeof(big));
    strlcpy(l1, s.connected ? "Bereit" : "Offline", sizeof(l1));
    c1 = s.connected ? dispSettings.statusOkColor : CLR_TEXT_DIM;
  } else if (kind == RV_DONE) {
    strlcpy(l1, failed ? "Druckfehler" : canceled ? "Abgebrochen" : "Fertig", sizeof(l1));
    c1 = failed ? CLR_RED : canceled ? CLR_YELLOW : dispSettings.finishColor;
    if (!failed && !canceled) {
      bigC = CLR_TEXT;
      if (formatFinishClock(l2, sizeof(l2), s)) c2 = dispSettings.etaColor;
      const uint16_t dur = historyLastDuration(rotState.displayIndex);
      if (dur) {
        char d[12];
        rvDuration(d, sizeof(d), dur);
        snprintf(l1, sizeof(l1), "in %s", d);
      }
    }
  } else if (paused) {
    strlcpy(l1, "Pause", sizeof(l1)); c1 = CLR_YELLOW;
  } else if (s.remainingMinutes > 0) {
    char d[12];
    rvDuration(d, sizeof(d), s.remainingMinutes);
    snprintf(l1, sizeof(l1), "noch %s", d);
    rvEta(l2, sizeof(l2), s.remainingMinutes);
    c2 = dispSettings.etaColor;
  } else strlcpy(l1, s.gcodeStateId == GCODE_PREPARE ? "bereitet vor" : "gleich fertig", sizeof(l1));
  const uint32_t mid = (rvStrHash(l2, rvStrHash(l1, rvStrHash(big))) ^ ((uint32_t)c1 << 16) ^ c2 ^ bigC) | 1u;
  if (mid != c.mid) {
    c.mid = mid; dirty = true;
    // The clock is wider than "100%": it sits lower, where the circle is wider.
    const int16_t dy = kind == RV_READY ? 6 : 0;
    if (c.kindP1 && (c.kindP1 == RV_READY + 1) != (kind == RV_READY))
      tft.fillCircle(g.cx, g.cy, RV_RI - 2, bg);
    c.kindP1 = kind + 1;
    rvLine(big, FONT_RING_NUM, g.cx, g.cy + 2 + dy, dy ? 117 : 113, bigC, bg, true);
    // Line 2 first: line 1 then only covers the empty top of its box.
    rvLine(l2, FONT_BODY, g.cx, g.cy + 32 + dy - dy / 3, 74, c2, bg);
    rvLine(l1, FONT_BODY, g.cx, g.cy + 13 + dy, 110, c1, bg);
  }

  // --- Job name; the running stage or a hint takes its place ---
  const char* stage = kind == RV_PRINT ? runningStageLabel(s) : nullptr;
  const bool doorWait = kind == RV_DONE && dpSettings.doorAckEnabled && s.doorSensorPresent && !s.doorAcknowledged;
  const char* job = stage ? stage : jobDisplayName(s);
  uint16_t jobC = stage ? dispSettings.statusOkColor : CLR_TEXT_DIM;
  if (doorWait) { job = land ? "Tür öffnen" : "Tür öffnen zum Beenden"; jobC = CLR_ORANGE; }
  else if (kind == RV_READY) job = !s.connected ? (land ? "Offline" : "Warte auf Drucker") : land ? "Kein Druck" : "Kein aktiver Druck";
  const uint32_t jh = (rvStrHash(job) ^ jobC) | 1u;
  if (jh != c.job) {
    c.job = jh; dirty = true;
    setFont(tft, FONT_BODY);
    char jb[72];
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(jobC, bg);
    const char* t = ellipsizeToWidth(tft, job && job[0] ? job : " ", g.jobW, jb, sizeof(jb));
    tft.setTextPadding(g.jobW);
    tft.drawString(t, g.jobX, g.jobY);
    tft.setTextPadding(0);
  }

  // --- AMS: colour bars of the feeding unit, active one framed ---
  const AmsState& a = s.ams;
  const int8_t u = rvAmsUnit(a);
  uint32_t ah = 2166136261u ^ (uint32_t)(u + 2) ^ ((uint32_t)a.activeTray << 8) ^ (a.vtPresent ? 0x40000u : 0u);
  ah = (ah ^ a.vtColorRgb565) * 16777619u;
  if (u >= 0) for (uint8_t t = 0; t < AMS_TRAYS_PER_UNIT; t++) {
    const AmsTray& tr = a.trays[u * AMS_TRAYS_PER_UNIT + t];
    ah = (ah ^ (tr.present ? (uint32_t)tr.colorRgb565 : 0x1FFFFu)) * 16777619u;
  }
  ah |= 1u;
  if (ah != c.ams) {
    c.ams = ah; dirty = true;
    const int16_t full4 = 4 * g.barW + 3 * g.gap + 8, y = g.amsY - g.barH / 2;
    tft.fillRect(g.amsX - full4 / 2, y - 4, full4, g.barH + 8, bg);
    auto bar = [&](int16_t x, bool present, uint16_t clr, bool active) {
      if (active) {
        tft.fillSmoothRoundRect(x - 4, y - 4, g.barW + 8, g.barH + 8, 6, CLR_TEXT);
        tft.fillSmoothRoundRect(x - 2, y - 2, g.barW + 4, g.barH + 4, 5, bg);
      }
      if (present) {
        tft.fillSmoothRoundRect(x, y, g.barW, g.barH, 4, clr);
        // Filament as dark (or light) as the background still needs an edge.
        if (rvNear(clr, bg)) tft.drawRoundRect(x, y, g.barW, g.barH, 4, CLR_TEXT_DIM);
      } else tft.drawRoundRect(x, y, g.barW, g.barH, 4, dispSettings.trackColor);
    };
    if (u >= 0) {
      uint8_t n = a.units[u].trayCount;
      if (n == 0 || n > AMS_TRAYS_PER_UNIT) n = AMS_TRAYS_PER_UNIT;
      int16_t x = g.amsX - (n * g.barW + (n - 1) * g.gap) / 2;
      for (uint8_t t = 0; t < n; t++, x += g.barW + g.gap) {
        const uint8_t idx = u * AMS_TRAYS_PER_UNIT + t;
        bar(x, a.trays[idx].present, a.trays[idx].colorRgb565, a.activeTray == idx);
      }
    } else if (a.vtPresent) bar(g.amsX - g.barW / 2, true, a.vtColorRgb565, a.activeTray == 254);
  }

  // --- Nozzle + bed. Amber while still heating towards the target. ---
  float tv[2] = { s.nozzleTemp, s.bedTemp }, tt[2] = { s.nozzleTarget, s.bedTarget };
  const char* lbl[2] = { "DÜSE", "BETT" };
  if (s.dualNozzle) {
    const uint8_t n = s.activeNozzle ? 1 : 0;
    tv[0] = s.nozzleTempN[n]; tt[0] = s.nozzleTargetN[n];
    lbl[0] = n ? "DÜSE L" : "DÜSE R";
  }
  const uint16_t base[2] = { dispSettings.nozzle.value, dispSettings.bed.value };
  for (uint8_t i = 0; i < 2; i++) {
    const int16_t v = (int16_t)lroundf(tv[i]);
    const uint16_t clr = (tt[i] > 0.0f && tv[i] < tt[i] - 4.0f) ? CLR_ORANGE : base[i];
    if (v == c.t[i] && clr == c.tc[i]) continue;
    c.t[i] = v; c.tc[i] = clr; dirty = true;
    const int16_t x = i ? g.t2X : g.t1X, y = i ? g.t2Y : g.t1Y;
    char buf[10];
    snprintf(buf, sizeof(buf), "%d°", v);
    setFont(tft, FONT_CARD_LBL);
    const int16_t split = x - 50 + tft.textWidth(lbl[0]) + 6;     // both cells share one column
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(CLR_TEXT_DIM, bg);
    tft.drawString(lbl[i], x - 50, y);
    setFont(tft, FONT_LARGE);
    tft.setTextColor(clr, bg);
    tft.setTextPadding(x + 54 - split);
    tft.drawString(buf, split, y);
    tft.setTextPadding(0);
  }

  if (dirty) markFrameDirty();
}
