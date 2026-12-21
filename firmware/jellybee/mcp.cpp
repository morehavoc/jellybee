// Minimal MCP server: JSON-RPC 2.0 over POST /mcp, answered with application/json (the spec allows that instead of
// an SSE stream). No sessions; every request carries the same Bearer key as the REST API.
// Methods: initialize, notifications/* (202, no body), ping, tools/list, tools/call (dispense, status, history).
#include "mcp.h"
#include "api.h"
#include "web.h"
#include "config.h"
#include "settings.h"
#include "util.h"

static const char *PROTOCOL = "2025-06-18";
static String clientName = "MCP";   // from the last initialize, so history says e.g. "Claude Code via MCP"

static void reply(const String &id, const String &result) {
  webSendJson(200, "{\"jsonrpc\":\"2.0\",\"id\":" + (id.length() ? id : String("null")) + ",\"result\":" + result + "}");
}

static void replyError(const String &id, int code, const String &msg) {
  JsonOut o;
  o.obj().str("jsonrpc", "2.0").raw("id", id).obj("error").num("code", (long)code).str("message", msg).end().end();
  webSendJson(200, o.text());
}

static String toolsList() {
  int cap, perCall;
  { StateLock l; cap = settings.dailyCap; perCall = settings.perCallMax; }
  String dispenseHelp = "Drop real jelly beans out of the Jellybee dispenser as a reward for the person at the desk. "
                        "Limits: at most " + String(perCall) + " beans per call and " + String(cap) +
                        " per day (call status to see how many are left today); asking for more is refused, not trimmed. "
                        "Give a short reason: it is logged and may be posted to a Beeminder goal. Use chance (0 to 1) "
                        "for a randomized reward: the roll may dispense nothing. Waits until the beans have dropped "
                        "(up to a minute) and returns how many the sensor actually counted.";
  JsonOut o;
  o.obj().arr("tools");
  o.obj().str("name", "dispense").str("description", dispenseHelp)
   .obj("inputSchema").str("type", "object")
    .obj("properties")
     .obj("count").str("type", "integer").num("minimum", 1L).num("maximum", (long)perCall).str("description", "How many beans").end()
     .obj("reason").str("type", "string").num("maxLength", 95L).str("description", "Why, in a few words (e.g. \"finished the run\")").end()
     .obj("chance").str("type", "number").num("minimum", 0L).num("maximum", 1L).str("description", "Optional probability that this roll dispenses at all").end()
    .end()
    .arr("required").str(nullptr, "count").end()
   .end().end();
  o.obj().str("name", "status")
   .str("description", "Jellybee status: beans dispensed today and left under the daily cap, per-call max, all-time "
                       "total, the last result, power and Wi-Fi.")
   .obj("inputSchema").str("type", "object").obj("properties").end().end().end();
  o.obj().str("name", "history").str("description", "Recent dispenses since the last restart, newest first (up to 50).")
   .obj("inputSchema").str("type", "object")
    .obj("properties").obj("limit").str("type", "integer").num("minimum", 1L).num("maximum", (long)HISTORY_LEN).end().end()
   .end().end();
  return o.end().end().text();
}

static String toolResult(const String &text, const String &data, bool isError) {
  JsonOut o;
  o.obj().arr("content").obj().str("type", "text").str("text", text).end().end();
  if (data.startsWith("{")) o.raw("structuredContent", data);   // structured content must be an object
  return o.boolean("isError", isError).end().text();
}

static void toolsCall(const String &id, const JsonIn &j) {
  String name;
  j.getStr("params.name", name);
  if (name == "dispense") {
    DispenseOutcome d = apiDispense(j, "params.arguments.", clientName, true);
    if (d.error.length()) return reply(id, toolResult(d.error, d.json, true));
    const HistoryEntry &e = d.entry;
    bool running = !strcmp(e.status, "running");
    String text = running ? "Still dispensing after a minute; check status or history for id " + String(e.id) + "."
                          : String(e.detail) + " (status " + e.status + ", id " + e.id + ")";
    bool bad = !running && strcmp(e.status, "ok") && strcmp(e.status, "miss");
    reply(id, toolResult(text, d.json, bad));
  } else if (name == "status") {
    String s = apiStatusJson();
    JsonIn st(s);
    long today = 0, cap = 0, left = 0, per = 0, total = 0; bool ok = true, busy = false;
    st.getInt("today", today); st.getInt("daily_cap", cap); st.getInt("left_today", left);
    st.getInt("per_call_max", per); st.getInt("total", total); bool sensed = false; st.getBool("power.sensed", sensed); st.getBool("power.ok", ok); st.getBool("busy", busy);
    String text = "Today " + String(today) + " of " + String(cap) + " beans (" + String(left) + " left), max " + String(per) +
                  " per call, " + String(total) + " all time." + (!sensed ? " Supply voltage unmonitored." : ok ? "" : " Power is low: needs a USB-C charger.") +
                  (busy ? " Busy dispensing now." : "");
    reply(id, toolResult(text, s, false));
  } else if (name == "history") {
    long limit = 10;
    j.getInt("params.arguments.limit", limit);
    String h = apiHistoryJson(constrain(limit, 1L, (long)HISTORY_LEN));
    reply(id, toolResult(h, "{\"history\":" + h + "}", false));
  } else {
    replyError(id, -32602, "Unknown tool: " + name);
  }
}

static void handleMcp() {
  if (!webCheckAuth()) return;
  const String &b = webBody();
  JsonIn j(b);
  if (!j.valid()) return replyError("", -32700, "Parse error");
  if (j.type() != JsonIn::OBJECT) return replyError("", -32600, "Send one JSON-RPC request per POST (no batches).");
  String method, id = j.raw("id");
  j.getStr("method", method);
  if (!id.length() || id == "null") { server.send(202); return; }   // a notification or a response: nothing to say

  if (method == "initialize") {
    String who;
    j.getStr("params.clientInfo.name", who);
    clientName = who.length() ? who.substring(0, 22) + " via MCP" : String("MCP");
    JsonOut o;
    o.obj().str("protocolVersion", PROTOCOL)
     .obj("capabilities").obj("tools").boolean("listChanged", false).end().end()
     .obj("serverInfo").str("name", "jellybee").str("title", "Jellybee jelly bean dispenser").str("version", JB_VERSION).end()
     .str("instructions", "A real jelly bean dispenser on someone's desk. Use dispense to give small rewards; respect the "
                          "per-call and daily caps (see status). Rewards are best kept small and meaningful.")
     .end();
    reply(id, o.text());
  } else if (method == "ping") {
    reply(id, "{}");
  } else if (method == "tools/list") {
    reply(id, toolsList());
  } else if (method == "tools/call") {
    toolsCall(id, j);
  } else {
    replyError(id, -32601, "Method not found: " + method);
  }
}

void mcpRegister() {
  webOnBody("/mcp", HTTP_POST, handleMcp);
  server.on("/mcp", HTTP_GET, [] { server.send(405, "text/plain", "This server does not offer an SSE stream; POST JSON-RPC to /mcp."); });
  server.on("/mcp", HTTP_DELETE, [] { server.send(405, "text/plain", "No sessions to end."); });
}
