// HTTP server plumbing shared by the page, the REST API (api.cpp) and MCP (mcp.cpp).
#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include "json.h"
#include <functional>

extern WebServer server;

void webBegin();
void webLoop();

// Route whose request body (up to MAX_BODY) is collected for the handler; bigger bodies get 413 before it runs.
void webOnBody(const char *uri, HTTPMethod method, std::function<void()> fn);
const String &webBody();

bool webCheckAuth();                         // Bearer token; sends 401 itself and returns false if wrong
void webSendJson(int code, const String &json);
void webSendError(int code, const String &msg);
