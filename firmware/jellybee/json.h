// Small JSON reader and writer. ArduinoJson would be nicer, but it costs ~40 KB of flash and the firmware has to
// fit the 1.25 MB OTA slot. Requests here are small objects, so the reader just looks values up by dotted path
// ("params.arguments.count") in the original text.
#pragma once
#include <Arduino.h>

class JsonIn {
 public:
  enum Type { NONE, OBJECT, ARRAY, STRING, NUMBER, BOOL, NUL };
  explicit JsonIn(const String &text);
  bool valid() const { return valid_; }          // well-formed JSON (nesting up to 16 deep)
  Type type(const char *path = "") const;        // NONE if the path is not there
  bool getInt(const char *path, long &out) const;     // whole numbers only
  bool getNum(const char *path, double &out) const;
  bool getBool(const char *path, bool &out) const;
  bool getStr(const char *path, String &out) const;   // unescaped, UTF-8
  String raw(const char *path) const;            // the value's JSON text, e.g. to echo a JSON-RPC id

 private:
  const String &s_;
  bool valid_;
  bool find(const char *path, int &start, int &end) const;
};

class JsonOut {
 public:
  JsonOut &obj(const char *key = nullptr);       // key is ignored inside arrays
  JsonOut &arr(const char *key = nullptr);
  JsonOut &end();                                // closes the innermost object or array
  JsonOut &str(const char *key, const char *v);
  JsonOut &str(const char *key, const String &v) { return str(key, v.c_str()); }
  JsonOut &num(const char *key, long v);
  JsonOut &num(const char *key, double v, int decimals);
  JsonOut &boolean(const char *key, bool v);
  JsonOut &null(const char *key);
  JsonOut &raw(const char *key, const String &json);   // already-serialised JSON
  const String &text() const { return out_; }

 private:
  String out_;
  bool first_[16];
  bool inArray_[16];
  int depth_ = 0;
  void key(const char *k);
};

void jsonEscape(String &out, const char *s);
