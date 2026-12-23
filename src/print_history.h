#pragma once
#include <Arduino.h>
#include "bambu_state.h"

// Last prints + lifetime totals, kept in NVS (written once per finished job).
enum PrintResult : uint8_t { PR_OK = 0, PR_FAILED = 1, PR_CANCELED = 2 };
#define HISTORY_MAX 12
struct PrintRec {
  uint32_t end;       // epoch seconds, 0 = clock was not set
  uint16_t minutes;   // 0 = start not observed
  uint8_t  result;
  uint8_t  slot;
  char     name[40];
};
struct PrintTotals { uint32_t ok, failed, canceled, minutes; };

void historyInit();
// Call once per loop and slot, before the caller updates its own previous state.
void historyTick(uint8_t slot, const BambuState& s, PrinterGcodeState prev);
uint8_t historyCount();
const PrintRec& historyAt(uint8_t i);          // 0 = newest
const PrintTotals& historyTotals();
uint16_t historyLastDuration(uint8_t slot);    // newest successful job of a slot, minutes
void historyClear();
