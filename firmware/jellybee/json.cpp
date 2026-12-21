#include "json.h"

// ---------------------------------------------------------------- reader
// Each skip function takes the index of a value's first character and returns the index just past it, or -1.
static int skipWs(const char *p, int i) {
  while (p[i] == ' ' || p[i] == '\t' || p[i] == '\n' || p[i] == '\r') i++;
  return i;
}

static int skipValue(const char *p, int i, int depth);

static int skipString(const char *p, int i) {
  if (p[i] != '"') return -1;
  for (i++; p[i]; i++) {
    if (p[i] == '"') return i + 1;
    if ((unsigned char)p[i] < 0x20) return -1;
    if (p[i] == '\\') {
      i++;
      if (p[i] == 'u') { for (int k = 1; k <= 4; k++) if (!isxdigit((unsigned char)p[i + k])) return -1; i += 4; }
      else if (!p[i] || !strchr("\"\\/bfnrt", p[i])) return -1;
    }
  }
  return -1;
}

static int skipNumber(const char *p, int i) {
  int s = i;
  if (p[i] == '-') i++;
  if (!isdigit((unsigned char)p[i])) return -1;
  while (isdigit((unsigned char)p[i])) i++;
  if (p[i] == '.') { i++; if (!isdigit((unsigned char)p[i])) return -1; while (isdigit((unsigned char)p[i])) i++; }
  if (p[i] == 'e' || p[i] == 'E') {
    i++;
    if (p[i] == '+' || p[i] == '-') i++;
    if (!isdigit((unsigned char)p[i])) return -1;
    while (isdigit((unsigned char)p[i])) i++;
  }
  return i > s ? i : -1;
}

static int skipContainer(const char *p, int i, int depth, char close, bool isObject) {
  if (depth > 16) return -1;
  i = skipWs(p, i + 1);
  if (p[i] == close) return i + 1;
  for (;;) {
    if (isObject) {
      i = skipString(p, i); if (i < 0) return -1;
      i = skipWs(p, i); if (p[i] != ':') return -1;
      i = skipWs(p, i + 1);
    }
    i = skipValue(p, i, depth + 1); if (i < 0) return -1;
    i = skipWs(p, i);
    if (p[i] == ',') { i = skipWs(p, i + 1); continue; }
    return p[i] == close ? i + 1 : -1;
  }
}

static int skipValue(const char *p, int i, int depth) {
  switch (p[i]) {
    case '{': return skipContainer(p, i, depth, '}', true);
    case '[': return skipContainer(p, i, depth, ']', false);
    case '"': return skipString(p, i);
    case 't': return strncmp(p + i, "true", 4) ? -1 : i + 4;
    case 'f': return strncmp(p + i, "false", 5) ? -1 : i + 5;
    case 'n': return strncmp(p + i, "null", 4) ? -1 : i + 4;
    default:  return skipNumber(p, i);
  }
}

JsonIn::JsonIn(const String &text) : s_(text) {
  const char *p = s_.c_str();
  int i = skipWs(p, 0);
  int e = skipValue(p, i, 0);
  valid_ = e >= 0 && p[skipWs(p, e)] == 0;
}

// Looks up "a.b.c" through nested objects; the empty path is the whole document.
bool JsonIn::find(const char *path, int &start, int &end) const {
  if (!valid_) return false;
  const char *p = s_.c_str();
  int i = skipWs(p, 0);
  while (*path) {
    const char *dot = strchr(path, '.');
    int klen = dot ? dot - path : strlen(path);
    if (p[i] != '{') return false;
    i = skipWs(p, i + 1);
    bool found = false;
    while (p[i] == '"') {
      int ke = skipString(p, i);
      bool match = ke - i - 2 == klen && !strncmp(p + i + 1, path, klen);
      i = skipWs(p, skipWs(p, ke) + 1);                  // past the ':'
      if (match) { found = true; break; }
      i = skipWs(p, skipValue(p, i, 0));
      if (p[i] == ',') i = skipWs(p, i + 1);
    }
    if (!found) return false;
    path += klen + (dot ? 1 : 0);
  }
  start = i;
  end = skipValue(p, i, 0);
  return end > start;
}

JsonIn::Type JsonIn::type(const char *path) const {
  int a, b;
  if (!find(path, a, b)) return NONE;
  switch (s_[a]) {
    case '{': return OBJECT;
    case '[': return ARRAY;
    case '"': return STRING;
    case 't': case 'f': return BOOL;
    case 'n': return NUL;
    default:  return NUMBER;
  }
}

// The text was validated as a JSON number already, so this only has to add it up (strtod costs 5 KB of flash).
bool JsonIn::getNum(const char *path, double &out) const {
  int a, b;
  if (type(path) != NUMBER || !find(path, a, b)) return false;
  const char *p = s_.c_str() + a;
  bool neg = *p == '-';
  if (neg) p++;
  double v = 0, scale = 1;
  while (isdigit((unsigned char)*p)) v = v * 10 + (*p++ - '0');
  if (*p == '.') for (p++; isdigit((unsigned char)*p); p++) { scale /= 10; v += (*p - '0') * scale; }
  if (*p == 'e' || *p == 'E') {
    p++;
    bool eneg = *p == '-';
    if (*p == '+' || *p == '-') p++;
    int e = 0;
    while (isdigit((unsigned char)*p) && e < 400) e = e * 10 + (*p++ - '0');
    while (e-- > 0) v = eneg ? v / 10 : v * 10;
  }
  out = neg ? -v : v;
  return true;
}

bool JsonIn::getInt(const char *path, long &out) const {
  double d;
  if (!getNum(path, d) || d != (double)(long)d || d > 1e9 || d < -1e9) return false;
  out = (long)d;
  return true;
}

bool JsonIn::getBool(const char *path, bool &out) const {
  int a, b;
  if (type(path) != BOOL || !find(path, a, b)) return false;
  out = s_[a] == 't';
  return true;
}

static void putUtf8(String &o, uint32_t c) {
  if (c < 0x80) o += (char)c;
  else if (c < 0x800) { o += (char)(0xC0 | c >> 6); o += (char)(0x80 | (c & 0x3F)); }
  else if (c < 0x10000) { o += (char)(0xE0 | c >> 12); o += (char)(0x80 | ((c >> 6) & 0x3F)); o += (char)(0x80 | (c & 0x3F)); }
  else { o += (char)(0xF0 | c >> 18); o += (char)(0x80 | ((c >> 12) & 0x3F)); o += (char)(0x80 | ((c >> 6) & 0x3F)); o += (char)(0x80 | (c & 0x3F)); }
}

bool JsonIn::getStr(const char *path, String &out) const {
  int a, b;
  if (type(path) != STRING || !find(path, a, b)) return false;
  out = "";
  const char *p = s_.c_str();
  for (int i = a + 1; i < b - 1; i++) {
    if (p[i] != '\\') { out += p[i]; continue; }
    char c = p[++i];
    if (c == 'u') {
      uint32_t cp = strtoul(String(s_.substring(i + 1, i + 5)).c_str(), nullptr, 16);
      i += 4;
      if (cp >= 0xD800 && cp < 0xDC00 && p[i + 1] == '\\' && p[i + 2] == 'u') {   // surrogate pair (emoji)
        uint32_t lo = strtoul(String(s_.substring(i + 3, i + 7)).c_str(), nullptr, 16);
        if (lo >= 0xDC00 && lo < 0xE000) { cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00); i += 6; }
      }
      putUtf8(out, cp);
    } else out += c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c == 'b' ? '\b' : c == 'f' ? '\f' : c;
  }
  return true;
}

String JsonIn::raw(const char *path) const {
  int a, b;
  return find(path, a, b) ? s_.substring(a, b) : String();
}

// ---------------------------------------------------------------- writer
void jsonEscape(String &out, const char *s) {
  out += '"';
  for (; *s; s++) {
    unsigned char c = *s;
    if (c == '"' || c == '\\') { out += '\\'; out += (char)c; }
    else if (c == '\n') out += "\\n";
    else if (c == '\r') out += "\\r";
    else if (c == '\t') out += "\\t";
    else if (c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); out += b; }
    else out += (char)c;
  }
  out += '"';
}

void JsonOut::key(const char *k) {
  if (depth_ > 0) {
    if (!first_[depth_ - 1]) out_ += ',';
    first_[depth_ - 1] = false;
    if (!inArray_[depth_ - 1] && k) { jsonEscape(out_, k); out_ += ':'; }
  }
}

JsonOut &JsonOut::obj(const char *k) {
  key(k); out_ += '{';
  if (depth_ < 16) { first_[depth_] = true; inArray_[depth_] = false; depth_++; }
  return *this;
}
JsonOut &JsonOut::arr(const char *k) {
  key(k); out_ += '[';
  if (depth_ < 16) { first_[depth_] = true; inArray_[depth_] = true; depth_++; }
  return *this;
}
JsonOut &JsonOut::end() {
  if (depth_ > 0) { depth_--; out_ += inArray_[depth_] ? ']' : '}'; }
  return *this;
}
JsonOut &JsonOut::str(const char *k, const char *v) { key(k); jsonEscape(out_, v ? v : ""); return *this; }
JsonOut &JsonOut::num(const char *k, long v) { key(k); out_ += String(v); return *this; }
JsonOut &JsonOut::num(const char *k, double v, int decimals) {
  char b[32];
  snprintf(b, sizeof b, "%.*f", decimals, v);
  key(k); out_ += b;
  return *this;
}
JsonOut &JsonOut::boolean(const char *k, bool v) { key(k); out_ += v ? "true" : "false"; return *this; }
JsonOut &JsonOut::null(const char *k) { key(k); out_ += "null"; return *this; }
JsonOut &JsonOut::raw(const char *k, const String &json) { key(k); out_ += json.length() ? json : String("null"); return *this; }
