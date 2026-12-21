// REST API: POST /api/dispense, GET /api/status, GET /api/history, POST /api/stop. Builders shared with MCP.
#pragma once
#include "json.h"
#include "dispense.h"

void apiRegister();
String apiStatusJson();
String apiHistoryJson(int limit);              // JSON array, newest first
String apiEntryJson(const HistoryEntry &e);

struct DispenseOutcome {
  int    http;          // 200 done, 202 still running, 4xx/503 refused
  String error;         // set when refused
  String json;          // the history entry, or {"error": ...}
  HistoryEntry entry;   // valid when error is empty
};
// Validates and runs a dispense described by `j` at `prefix` (e.g. "" for a REST body, "params.arguments." for MCP):
// count, reason, chance, and (REST only) source and wait.
DispenseOutcome apiDispense(const JsonIn &j, const char *prefix, const String &source, bool wait);
