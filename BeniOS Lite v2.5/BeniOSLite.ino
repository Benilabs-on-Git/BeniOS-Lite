/*
  BeniOS Lite  -  a blue desktop OS drawn BY the ESP32-S3 itself
  ---------------------------------------------------------------
  The ESP32 renders every pixel (windows, text, icons) into a 480x272 framebuffer and streams
  the changed tiles to your browser. Your laptop/phone only shows the picture and sends mouse + keyboard.

  1. Join the OPEN Wi-Fi "BeniPC"  2. open http://192.168.4.1 (a captive portal usually opens it by itself)
  Apps: Wi-Fi (connect to any network), Browser, Files + App Store (SD card), System.

  Files in this sketch folder:  BeniOSLite.ino   beni_ui.h   index_html.h
  Board: ESP32S3 Dev Module, Arduino-ESP32 core 3.x, USB CDC On Boot: Enabled
  SD (SPI): SCK=12 MISO=13 MOSI=11 CS=10  (change below)
*/
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Preferences.h>
#include <SPI.h>
#include <SD.h>
#include <time.h>
#include <mbedtls/base64.h>
#include "beni_ui.h"
#include "index_html.h"

#define AP_SSID "BeniPC"
#define SD_SCK  12
#define SD_MISO 13
#define SD_MOSI 11
#define SD_CS   10

WebServer server(80);
DNSServer dns;
Preferences prefs;
bool sdOk = false, timeSet = false;
uint32_t lastSd = 0, wstart = 0;
int wst = 0;  // 0 idle, 1 connecting, 3 failed
String pendSsid, pendPass;
uint32_t tileHash[NTILES]; uint32_t tileVer[NTILES]; uint32_t gVer = 0;

// ---------------- hooks used by the UI ----------------
void hw_scan_start() { WiFi.scanDelete(); WiFi.scanNetworks(true); }
int hw_scan_state() { int n = WiFi.scanComplete(); return n == WIFI_SCAN_RUNNING ? 1 : n >= 0 ? 2 : 0; }
int hw_scan_n() { int n = WiFi.scanComplete(); return n > 0 ? n : 0; }
void hw_scan_get(int i, char *ssid, int n, int *rssi, bool *sec) {
  strncpy(ssid, WiFi.SSID(i).c_str(), n - 1); ssid[n - 1] = 0; *rssi = WiFi.RSSI(i); *sec = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
}
void hw_connect(const char *ssid, const char *pass) {
  pendSsid = ssid; pendPass = pass; WiFi.disconnect(false);
  WiFi.begin(ssid, strlen(pass) ? pass : nullptr); wst = 1; wstart = millis();
}
void hw_forget() { prefs.remove("ssid"); prefs.remove("pass"); WiFi.disconnect(false, true); wst = 0; }
int hw_conn_state() { return wst == 1 ? 1 : WiFi.status() == WL_CONNECTED ? 2 : wst == 3 ? 3 : 0; }
void hw_sta_info(char *ssid, int n, char *ip, int m, int *rssi) {
  bool on = WiFi.status() == WL_CONNECTED;
  strncpy(ssid, on ? WiFi.SSID().c_str() : "", n - 1); ssid[n - 1] = 0;
  strncpy(ip, on ? WiFi.localIP().toString().c_str() : "", m - 1); ip[m - 1] = 0; *rssi = on ? WiFi.RSSI() : 0;
}
bool hw_sd_ok() { return sdOk; }
void hw_sd_info(unsigned *u, unsigned *t) { *u = (unsigned)(SD.usedBytes() / 1048576); *t = (unsigned)(SD.totalBytes() / 1048576); }
int hw_ls(const char *path, FEnt *out, int max) {
  if (!sdOk) return -1;
  File d = SD.open(path); if (!d || !d.isDirectory()) return -1;
  int n = 0;
  for (File f = d.openNextFile(); f && n < max; f = d.openNextFile()) {
    String nm = f.name(); int s = nm.lastIndexOf('/'); if (s >= 0) nm = nm.substring(s + 1);
    strncpy(out[n].name, nm.c_str(), 35); out[n].name[35] = 0; out[n].dir = f.isDirectory(); out[n].size = f.size(); n++;
  }
  d.close(); return n;
}
int hw_read(const char *path, char *buf, int max) {
  if (!sdOk) return -1; File f = SD.open(path); if (!f || f.isDirectory()) return -1;
  int n = f.read((uint8_t *)buf, max); f.close(); if (n < 0) return -1; buf[n] = 0; return n;
}
int hw_read_at(const char *path, uint32_t off, char *buf, int n) {
  if (!sdOk) return -1; File f = SD.open(path); if (!f) return -1;
  if (!f.seek(off)) { f.close(); return -1; } int r = f.read((uint8_t *)buf, n); f.close(); return r;
}
void *hw_alloc(unsigned n) { void *p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM); if (!p) p = malloc(n); return p; }
bool hw_rename(const char *from, const char *to) { return sdOk && !SD.exists(to) && SD.rename(from, to); }
bool hw_mkdir(const char *path) { return sdOk && !SD.exists(path) && SD.mkdir(path); }
void hw_free(void *p) { free(p); }
bool hw_write(const char *path, const char *data, int n) {
  if (!sdOk) return false; SD.remove(path); File f = SD.open(path, FILE_WRITE); if (!f) return false;
  bool ok = f.write((const uint8_t *)data, n) == (size_t)n; f.close(); return ok;
}
bool hw_rm(const char *path) {
  if (!sdOk || !strcmp(path, "/")) return false;
  File f = SD.open(path); bool dir = f && f.isDirectory(); f.close(); return dir ? SD.rmdir(path) : SD.remove(path);
}
void hw_time(char *o, int n) {
  struct tm t;
  if (timeSet && getLocalTime(&t, 0)) snprintf(o, n, "%02d:%02d", t.tm_hour, t.tm_min);
  else { unsigned s = millis() / 1000; snprintf(o, n, "up %um", s / 60); }
}
unsigned hw_uptime() { return millis() / 1000; }
unsigned hw_heap() { return ESP.getFreeHeap() / 1024; }
int hw_clients() { return WiFi.softAPgetStationNum(); }

static bool beginHttp(HTTPClient &h, WiFiClientSecure &sc, WiFiClient &pc, const char *url) {
  h.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  h.setUserAgent("Mozilla/5.0 (BeniOS Lite; ESP32-S3)"); h.setTimeout(12000); h.setReuse(false);
  if (!strncmp(url, "https://", 8)) { sc.setInsecure(); return h.begin(sc, url); }
  if (!strncmp(url, "http://", 7)) return h.begin(pc, url);
  return false;
}
struct BufOut : public Stream {  // collects the body into a fixed buffer, ignores the rest
  char *b; int max, n = 0;
  int available() override { return 0; } int read() override { return -1; } int peek() override { return -1; }
  size_t write(uint8_t c) override { if (n < max - 1) b[n++] = c; return 1; }
  size_t write(const uint8_t *p, size_t len) override { size_t k = min((size_t)(max - 1 - n), len); memcpy(b + n, p, k); n += k; return len; }
};
int hw_fetch(const char *url, char *buf, int max, char *err, int en) {
  if (WiFi.status() != WL_CONNECTED) { strncpy(err, "not online", en); return -1; }
  HTTPClient h; WiFiClientSecure sc; WiFiClient pc;
  if (!beginHttp(h, sc, pc, url)) { strncpy(err, "bad URL", en); return -1; }
  int code = h.GET();
  if (code <= 0) { strncpy(err, h.errorToString(code).c_str(), en - 1); err[en - 1] = 0; h.end(); return -1; }
  BufOut o; o.b = buf; o.max = max; h.writeToStream(&o); h.end(); buf[o.n] = 0;
  if (code >= 400 && o.n == 0) { snprintf(err, en, "HTTP %d", code); return -1; }
  return o.n;
}
int hw_download(const char *url, const char *path, char *err, int en) {
  if (WiFi.status() != WL_CONNECTED) { strncpy(err, "not online", en); return -1; }
  HTTPClient h; WiFiClientSecure sc; WiFiClient pc;
  if (!beginHttp(h, sc, pc, url)) { strncpy(err, "bad URL", en); return -1; }
  int code = h.GET();
  if (code != 200) { snprintf(err, en, "HTTP %d", code); h.end(); return -1; }
  SD.remove(path); File f = SD.open(path, FILE_WRITE);
  if (!f) { strncpy(err, "cannot write SD", en); h.end(); return -1; }
  int r = h.writeToStream(&f); size_t sz = f.size(); f.close(); h.end();
  if (r < 0) { SD.remove(path); strncpy(err, "download failed", en); return -1; }
  return (int)sz;
}


// ---------------- generic HTTPS (used by the AI app) + saved settings ----------------
int hw_http(const char *method, const char *url, const char *hdrs, const char *body, char *buf, int max, int *code, char *err, int en) {
  if (WiFi.status() != WL_CONNECTED) { strncpy(err, "not online (use Wi-Fi app)", en); return -1; }
  HTTPClient h; WiFiClientSecure sc; WiFiClient pc;
  if (!beginHttp(h, sc, pc, url)) { strncpy(err, "bad URL", en); return -1; }
  h.setTimeout(40000);
  String hs = hdrs; int i = 0;
  while (i < (int)hs.length()) { int e = hs.indexOf('\n', i); if (e < 0) e = hs.length(); String l = hs.substring(i, e); int c = l.indexOf(':'); if (c > 0) h.addHeader(l.substring(0, c), l.substring(c + 1)); i = e + 1; }
  int rc = !strcmp(method, "POST") ? h.POST((uint8_t *)body, strlen(body)) : h.GET();
  if (rc <= 0) { strncpy(err, h.errorToString(rc).c_str(), en - 1); err[en - 1] = 0; h.end(); return -1; }
  BufOut o; o.b = buf; o.max = max; h.writeToStream(&o); h.end(); buf[o.n] = 0; *code = rc; return o.n;
}
bool hw_pref_get(const char *k, char *v, int n) { String s = prefs.getString(k, ""); if (!s.length()) return false; strncpy(v, s.c_str(), n - 1); v[n - 1] = 0; return true; }
void hw_pref_set(const char *k, const char *v) { prefs.putString(k, v); }

// ---------------- B-mail: minimal POP3S (995) + SMTPS (465) ----------------
static bool rdLine(WiFiClientSecure &c, char *b, int n, uint32_t to = 12000) {
  int i = 0; uint32_t t = millis();
  while (millis() - t < to) {
    while (c.available()) { char ch = c.read(); if (ch == '\n') { b[i] = 0; return true; } if (ch != '\r' && i < n - 1) b[i++] = ch; t = millis(); }
    if (!c.connected() && !c.available()) break; delay(2);
  }
  b[i] = 0; return i > 0;
}
static bool popCmd(WiFiClientSecure &c, const char *cmd, char *l, int n) { c.print(cmd); c.print("\r\n"); return rdLine(c, l, n) && l[0] == '+'; }
static bool popOpen(WiFiClientSecure &c, const char *host, const char *user, const char *pass, char *err, int en) {
  char l[160]; c.setInsecure(); c.setTimeout(12);
  if (!host[0] || !user[0]) { strncpy(err, "fill in Setup first", en); return false; }
  if (!c.connect(host, 995)) { strncpy(err, "cannot connect (online?)", en); return false; }
  if (!rdLine(c, l, sizeof l) || l[0] != '+') { strncpy(err, "no greeting", en); return false; }
  char cmd[140]; snprintf(cmd, sizeof cmd, "USER %s", user);
  if (!popCmd(c, cmd, l, sizeof l)) { snprintf(err, en, "%.50s", l); return false; }
  snprintf(cmd, sizeof cmd, "PASS %s", pass);
  if (!popCmd(c, cmd, l, sizeof l)) { snprintf(err, en, "%.50s", l[0] ? l : "login rejected"); return false; }
  return true;
}
static int popList(const char *host, const char *user, const char *pass, MHead *o, int max, int *total, char *err, int en) {
  WiFiClientSecure c; if (WiFi.status() != WL_CONNECTED) { strncpy(err, "not online", en); return -1; }
  if (!popOpen(c, host, user, pass, err, en)) return -1;
  char l[300]; if (!popCmd(c, "STAT", l, sizeof l)) { strncpy(err, "STAT failed", en); return -1; }
  int n = atoi(tailp(l, 4)); *total = n; int cnt = 0;
  for (int i = n; i >= 1 && cnt < max; i--, cnt++) {
    snprintf(l, sizeof l, "TOP %d 0", i); MHead &m = o[cnt]; m.from[0] = m.subj[0] = m.date[0] = 0;
    if (!popCmd(c, l, l, sizeof l)) continue;
    char *cur = nullptr; int cap = 0;
    while (rdLine(c, l, sizeof l)) {
      if (!strcmp(l, ".")) break;
      if (!strncasecmp(l, "From:", 5)) { cur = m.from; cap = sizeof m.from; strncpy(cur, l + 6, cap - 1); cur[cap - 1] = 0; }
      else if (!strncasecmp(l, "Subject:", 8)) { cur = m.subj; cap = sizeof m.subj; strncpy(cur, l + 9, cap - 1); cur[cap - 1] = 0; }
      else if (!strncasecmp(l, "Date:", 5)) { cur = m.date; cap = sizeof m.date; strncpy(cur, l + 6, cap - 1); cur[cap - 1] = 0; }
      else if ((l[0] == ' ' || l[0] == '\t') && cur) { int k = strlen(cur); if (k < cap - 2) { cur[k++] = ' '; strncpy(cur + k, l + 1, cap - 1 - k); cur[cap - 1] = 0; } }
      else cur = nullptr;
    }
  }
  c.print("QUIT\r\n"); c.stop(); return cnt;
}
static int popRaw(const char *host, const char *user, const char *pass, int idx, char *buf, int max, char *err, int en) {
  WiFiClientSecure c; if (!popOpen(c, host, user, pass, err, en)) return -1;
  char cmd[24], l[400]; snprintf(cmd, sizeof cmd, "RETR %d", idx);
  if (!popCmd(c, cmd, l, sizeof l)) { strncpy(err, "message not found", en); return -1; }
  int n = 0;
  while (rdLine(c, l, sizeof l, 15000)) {
    if (!strcmp(l, ".")) break;
    const char *p = (l[0] == '.' && l[1] == '.') ? l + 1 : l; int k = strlen(p);
    if (n + k + 2 < max) { memcpy(buf + n, p, k); n += k; buf[n++] = '\n'; }
  }
  buf[n] = 0; c.print("QUIT\r\n"); c.stop(); return n;
}

// ---- IMAP over SSL (993): works with Gmail, Yahoo, iCloud, GMX, Zoho, Fastmail, ... ----
static const char *tailp(const char *l, int k) { return strlen(l) > (size_t)k ? l + k : ""; }
static String stripPass(const char *host, const char *pass) { String p = pass; if (strstr(host, "gmail") || strstr(host, "google")) p.replace(" ", ""); return p; }
static String imQuote(const String &s) { String o = "\""; for (size_t i = 0; i < s.length(); i++) { if (s[i] == '"' || s[i] == '\\') o += '\\'; o += s[i]; } return o + "\""; }
static int imLit(WiFiClientSecure &c, int len, char *buf, int cap, bool stripCR) {
  int n = 0, done = 0; uint8_t tmp[256]; uint32_t t = millis();
  while (done < len) {
    int av = c.available();
    if (av <= 0) { if (millis() - t > 15000 || !c.connected()) break; delay(1); continue; }
    int k = c.read(tmp, imin(av, imin(256, len - done))); if (k <= 0) continue; t = millis(); done += k;
    for (int i = 0; i < k; i++) { if (stripCR && tmp[i] == '\r') continue; if (buf && n < cap - 1) buf[n++] = tmp[i]; }
  }
  if (buf) buf[n] = 0; return n;
}
static bool imapOpen(WiFiClientSecure &c, const char *host, const char *user, const char *pass, char *err, int en) {
  c.setInsecure(); c.setTimeout(15); char l[300];
  if (!host[0] || !user[0]) { strncpy(err, "fill in Setup first", en); return false; }
  if (!c.connect(host, 993)) { snprintf(err, en, "cannot reach %.28s:993", host); return false; }
  if (!rdLine(c, l, sizeof l, 15000) || (strncmp(l, "* OK", 4) && strncmp(l, "* PREAUTH", 9))) { strncpy(err, "no IMAP greeting", en); return false; }
  c.print("a1 LOGIN " + imQuote(user) + " " + imQuote(stripPass(host, pass)) + "\r\n");
  while (rdLine(c, l, sizeof l, 20000)) {
    if (!strncmp(l, "a1 ", 3)) { if (!strncmp(l + 3, "OK", 2)) return true; snprintf(err, en, "%.55s", tailp(l, 6)); return false; }
  }
  strncpy(err, "login timeout", en); return false;
}
static bool imapSelect(WiFiClientSecure &c, int *exists, char *err, int en) {
  char l[400]; c.print("a2 SELECT INBOX\r\n"); *exists = 0;
  while (rdLine(c, l, sizeof l, 20000)) {
    if (l[0] == '*' && strstr(l, "EXISTS")) *exists = atoi(l + 2);
    if (!strncmp(l, "a2 ", 3)) { if (!strncmp(l + 3, "OK", 2)) return true; snprintf(err, en, "%.55s", tailp(l, 6)); return false; }
  }
  strncpy(err, "select timeout", en); return false;
}
static int imapList(const char *host, const char *user, const char *pass, MHead *o, int max, int *total, char *err, int en) {
  WiFiClientSecure c; if (!imapOpen(c, host, user, pass, err, en)) return -1;
  int n; if (!imapSelect(c, &n, err, en)) return -1;
  *total = n; if (n <= 0) { c.print("a9 LOGOUT\r\n"); c.stop(); return 0; }
  int start = imax(1, n - max + 1), cnt = n - start + 1; for (int i = 0; i < cnt; i++) o[i].from[0] = o[i].subj[0] = o[i].date[0] = 0;
  char cmd[100], l[400], hb[700]; snprintf(cmd, sizeof cmd, "a3 FETCH %d:%d (BODY.PEEK[HEADER.FIELDS (FROM SUBJECT DATE)])\r\n", start, n); c.print(cmd);
  while (rdLine(c, l, sizeof l, 20000)) {
    if (!strncmp(l, "a3 ", 3)) break;
    if (l[0] == '*' && strstr(l, " FETCH")) {
      int num = atoi(l + 2); char *br = strrchr(l, '{'); int len = br ? atoi(br + 1) : 0;
      if (len > 0) {
        int got = imLit(c, len, hb, sizeof hb, false); int idx = n - num;
        if (idx >= 0 && idx < cnt) { hdrGet(hb, got, "from", o[idx].from, sizeof o[idx].from); hdrGet(hb, got, "subject", o[idx].subj, sizeof o[idx].subj); hdrGet(hb, got, "date", o[idx].date, sizeof o[idx].date); }
        rdLine(c, l, sizeof l, 10000);
      }
    }
  }
  c.print("a9 LOGOUT\r\n"); c.stop(); return cnt;
}
static int imapRaw(const char *host, const char *user, const char *pass, int idx, char *buf, int max, char *err, int en) {
  WiFiClientSecure c; if (!imapOpen(c, host, user, pass, err, en)) return -1;
  int n; if (!imapSelect(c, &n, err, en)) return -1;
  char cmd[80], l[400]; snprintf(cmd, sizeof cmd, "a3 FETCH %d (BODY.PEEK[]<0.%d>)\r\n", idx, imin(max - 1, 7000)); c.print(cmd);
  int got = 0; buf[0] = 0;
  while (rdLine(c, l, sizeof l, 25000)) {
    if (!strncmp(l, "a3 ", 3)) break;
    if (l[0] == '*' && strstr(l, " FETCH")) { char *br = strrchr(l, '{'); int len = br ? atoi(br + 1) : 0; if (len > 0) { got = imLit(c, len, buf, max, true); rdLine(c, l, sizeof l, 10000); } }
  }
  c.print("a9 LOGOUT\r\n"); c.stop();
  if (got <= 0) { strncpy(err, "message empty or not found", en); return -1; }
  return got;
}
int hw_mail_list(const char *host, const char *user, const char *pass, int proto, MHead *o, int max, int *total, char *err, int en) {
  if (WiFi.status() != WL_CONNECTED) { strncpy(err, "not online (use Wi-Fi app)", en); return -1; }
  return proto == 1 ? popList(host, user, pass, o, max, total, err, en) : imapList(host, user, pass, o, max, total, err, en);
}
int hw_mail_raw(const char *host, const char *user, const char *pass, int proto, int idx, char *buf, int max, char *err, int en) {
  if (WiFi.status() != WL_CONNECTED) { strncpy(err, "not online (use Wi-Fi app)", en); return -1; }
  return proto == 1 ? popRaw(host, user, pass, idx, buf, max, err, en) : imapRaw(host, user, pass, idx, buf, max, err, en);
}
static int smtpRead(WiFiClientSecure &c, char *l, int n) { do { if (!rdLine(c, l, n)) return -1; } while (l[3] == '-'); return atoi(l); }
static int smtpCmd(WiFiClientSecure &c, const char *cmd, char *l, int n) { c.print(cmd); c.print("\r\n"); return smtpRead(c, l, n); }
static String b64(const char *s) { unsigned char o[220]; size_t ol = 0; mbedtls_base64_encode(o, sizeof o, &ol, (const unsigned char *)s, strlen(s)); return String((char *)o).substring(0, ol); }
bool hw_mail_send(const char *host, const char *user, const char *pass, const char *from, const char *to, const char *subj, const char *body, char *err, int en) {
  WiFiClientSecure c; c.setInsecure(); c.setTimeout(12); char l[200];
  if (WiFi.status() != WL_CONNECTED) { strncpy(err, "not online", en); return false; }
  if (!host[0] || !user[0]) { strncpy(err, "fill in Setup first", en); return false; }
  if (!c.connect(host, 465)) { snprintf(err, en, "cannot reach %.24s:465 (587-only?)", host); return false; }
  if (smtpRead(c, l, sizeof l) != 220) { strncpy(err, "no SMTP greeting", en); return false; }
  if (smtpCmd(c, "EHLO beni", l, sizeof l) != 250) { strncpy(err, "EHLO refused", en); return false; }
  String pw = stripPass(host, pass);
  if (smtpCmd(c, "AUTH LOGIN", l, sizeof l) == 334) {
    if (smtpCmd(c, b64(user).c_str(), l, sizeof l) != 334) { strncpy(err, "bad user", en); return false; }
    if (smtpCmd(c, b64(pw.c_str()).c_str(), l, sizeof l) != 235) { snprintf(err, en, "login rejected: %.28s", tailp(l, 4)); return false; }
  } else {  // some servers only offer AUTH PLAIN
    unsigned char raw[200], o[300]; int rl = 0, ul = imin((int)strlen(user), 90), pl2 = imin((int)pw.length(), 90); size_t ol = 0;
    raw[rl++] = 0; memcpy(raw + rl, user, ul); rl += ul; raw[rl++] = 0; memcpy(raw + rl, pw.c_str(), pl2); rl += pl2;
    mbedtls_base64_encode(o, sizeof o, &ol, raw, rl); o[ol] = 0;
    String cmd2 = String("AUTH PLAIN ") + (char *)o;
    if (smtpCmd(c, cmd2.c_str(), l, sizeof l) != 235) { snprintf(err, en, "login rejected: %.28s", tailp(l, 4)); return false; }
  }
  String cmd = String("MAIL FROM:<") + from + ">"; if (smtpCmd(c, cmd.c_str(), l, sizeof l) != 250) { strncpy(err, "sender refused", en); return false; }
  cmd = String("RCPT TO:<") + to + ">"; if (smtpCmd(c, cmd.c_str(), l, sizeof l) / 100 != 2) { strncpy(err, "recipient refused", en); return false; }
  if (smtpCmd(c, "DATA", l, sizeof l) != 354) { strncpy(err, "DATA refused", en); return false; }
  c.printf("From: <%s>\r\nTo: <%s>\r\nSubject: %s\r\nMIME-Version: 1.0\r\nContent-Type: text/plain; charset=us-ascii\r\n\r\n", from, to, subj);
  String b = body; int i = 0;
  while (i <= (int)b.length()) { int e = b.indexOf('\n', i); if (e < 0) e = b.length(); String ln = b.substring(i, e); if (ln.startsWith(".")) c.print("."); c.print(ln); c.print("\r\n"); i = e + 1; }
  if (smtpCmd(c, ".", l, sizeof l) != 250) { snprintf(err, en, "not accepted %.30s", l); return false; }
  c.print("QUIT\r\n"); c.stop(); return true;
}

// ---------------- video proxy: /vid?url=...  (supports Range so the player can seek) ----------------
struct ClientOut : public Stream {
  WiFiClient *c;
  int available() override { return 0; } int read() override { return -1; } int peek() override { return -1; }
  size_t write(uint8_t b) override { return write(&b, 1); }
  size_t write(const uint8_t *p, size_t n) override {
    size_t w = 0; int idle = 0;
    while (w < n) { if (!c->connected()) return 0; size_t k = c->write(p + w, n - w); if (k == 0) { if (++idle > 3000) return 0; delay(1); } else { w += k; idle = 0; } }
    return n;
  }
};
void handleVid() {
  String url = server.arg("url"); WiFiClient client = server.client();
  if (WiFi.status() != WL_CONNECTED || !url.length()) { server.send(503, "text/plain", "ESP32 is not online. Connect it in the Wi-Fi app."); return; }
  HTTPClient h; WiFiClientSecure sc; WiFiClient pc;
  if (!beginHttp(h, sc, pc, url.c_str())) { server.send(400, "text/plain", "bad url"); return; }
  h.setTimeout(20000);
  const char *keys[] = {"Content-Type", "Content-Length", "Content-Range"}; h.collectHeaders(keys, 3);
  if (server.hasHeader("Range")) h.addHeader("Range", server.header("Range"));
  int code = h.GET();
  if (code <= 0) { server.send(502, "text/plain", "fetch failed: " + h.errorToString(code)); h.end(); return; }
  String ct = h.header("Content-Type"); if (!ct.length()) ct = "video/mp4";
  int len = h.getSize();
  client.printf("HTTP/1.1 %d %s\r\nContent-Type: %s\r\nAccept-Ranges: bytes\r\nAccess-Control-Allow-Origin: *\r\nConnection: close\r\n", code, code == 206 ? "Partial Content" : code == 200 ? "OK" : "Error", ct.c_str());
  if (len >= 0) client.printf("Content-Length: %d\r\n", len);
  if (h.header("Content-Range").length()) client.printf("Content-Range: %s\r\n", h.header("Content-Range").c_str());
  client.print("\r\n");
  ClientOut out; out.c = &client; h.writeToStream(&out); h.end(); client.stop();
}

// ---------------- SD ----------------
void trySd() {
  SD.end(); SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  sdOk = SD.begin(SD_CS, SPI, 20000000) && SD.cardType() != CARD_NONE;
  if (!sdOk) return;
  if (!SD.exists("/apps")) SD.mkdir("/apps");
  if (!SD.exists("/downloads")) SD.mkdir("/downloads");
  if (!SD.exists("/wallpapers")) SD.mkdir("/wallpapers");
  if (!SD.exists("/desktop")) SD.mkdir("/desktop");
  if (!SD.exists("/apps/hello.bapp")) {
    File f = SD.open("/apps/hello.bapp", FILE_WRITE);
    if (f) {
      f.print("# BeniOS app format (.bapp): title, size, text X Y COLOR msg, rect X Y W H COLOR, circle X Y R COLOR,\n"
              "# btn X Y W H Label|web URL  /  |app wifi|web|files|store|sys  /  |open /path  /  |close\n"
              "title Hello\nsize 220 110\nrect 6 6 208 22 4\ntext 14 13 10 Hello from an SD app!\ncircle 22 62 10 14\n"
              "btn 44 40 120 16 Open Wikipedia|web https://en.wikipedia.org\nbtn 44 62 120 16 Wi-Fi settings|app wifi\nbtn 44 84 120 16 Close|close\n");
      f.close();
    }
  }
}

// ---------------- frame streaming ----------------
static void renderFrame() {
  if (!ui_needs_render(millis())) return;
  ui_render(); bool any = false; gVer++;
  for (int t = 0; t < NTILES; t++) {
    int tx = t % TCX, ty = t / TCX; uint32_t hsh = 2166136261u;
    for (int r = 0; r < TSZ; r++) { const uint8_t *p = FB + (ty * TSZ + r) * (FBW / 2) + tx * (TSZ / 2); for (int i = 0; i < TSZ / 2; i++) hsh = (hsh ^ p[i]) * 16777619u; }
    if (hsh != tileHash[t]) { tileHash[t] = hsh; tileVer[t] = gVer; any = true; }
  }
  if (!any) gVer--;
}
void handleFb() {
  uint32_t v = (uint32_t)server.arg("v").toInt();
  if (server.hasArg("e")) ui_events(server.arg("e").c_str());
  renderFrame();
  uint16_t cnt = 0; for (int t = 0; t < NTILES; t++) if (tileVer[t] > v) cnt++;
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Expose-Headers", "X-Beni-Video");
  if (ui_video()[0]) { String e; for (const char *p = ui_video(); *p; p++) { if (isalnum((unsigned char)*p) || strchr("-_.~", *p)) e += *p; else { char t[4]; snprintf(t, 4, "%%%02X", (unsigned char)*p); e += t; } } server.sendHeader("X-Beni-Video", e); }  // lets BeniOS_Viewer.html (opened from disk) talk to the ESP32
  server.setContentLength(6 + (size_t)cnt * 130);
  server.send(200, "application/octet-stream", "");
  static uint8_t buf[1400]; int bl = 0;
  buf[bl++] = gVer; buf[bl++] = gVer >> 8; buf[bl++] = gVer >> 16; buf[bl++] = gVer >> 24; buf[bl++] = cnt; buf[bl++] = cnt >> 8;
  for (int t = 0; t < NTILES; t++) {
    if (tileVer[t] <= v) continue;
    int tx = t % TCX, ty = t / TCX;
    if (bl + 130 > (int)sizeof buf) { server.sendContent((const char *)buf, bl); bl = 0; }
    buf[bl++] = tx; buf[bl++] = ty;
    for (int r = 0; r < TSZ; r++) { memcpy(buf + bl, FB + (ty * TSZ + r) * (FBW / 2) + tx * (TSZ / 2), TSZ / 2); bl += TSZ / 2; }
  }
  if (bl) server.sendContent((const char *)buf, bl);
}
// Upload of a picture from the viewer page (already converted to a 480x272 BMP) -> /wallpapers, then used as background
File upF; bool upOk = false; String upPath, pendingWall;
void uploadDone() { server.sendHeader("Access-Control-Allow-Origin", "*"); server.send(upOk ? 200 : 500, "text/plain", upOk ? "ok" : "no SD card or write error"); }
void uploadData() {
  HTTPUpload &u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    String n = u.filename, o; for (size_t i = 0; i < n.length() && o.length() < 40; i++) if (isalnum(n[i]) || n[i] == '.' || n[i] == '_' || n[i] == '-') o += n[i];
    if (!o.endsWith(".bmp")) o += ".bmp";
    upOk = false; if (sdOk) { upPath = "/wallpapers/" + o; SD.remove(upPath); upF = SD.open(upPath, FILE_WRITE); upOk = (bool)upF; }
  } else if (u.status == UPLOAD_FILE_WRITE) { if (upF && upF.write(u.buf, u.currentSize) != u.currentSize) upOk = false; }
  else if (u.status == UPLOAD_FILE_END) { if (upF) upF.close(); if (upOk) pendingWall = upPath; }
  else if (u.status == UPLOAD_FILE_ABORTED) { if (upF) upF.close(); upOk = false; }
}
void notFound() { server.sendHeader("Location", "http://192.168.4.1/", true); server.send(302, "text/plain", ""); }

void setup() {
  Serial.begin(115200);
  prefs.begin("beni", false);
  WiFi.mode(WIFI_AP_STA); WiFi.setAutoReconnect(true);
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  WiFi.softAP(AP_SSID, nullptr, 6, 0, 8);  // no password = open network
  dns.start(53, "*", IPAddress(192, 168, 4, 1));
  String s = prefs.getString("ssid", ""), p = prefs.getString("pass", "");
  if (s.length()) { WiFi.begin(s.c_str(), p.length() ? p.c_str() : nullptr); wst = 1; wstart = millis(); }
  trySd(); ui_init();
  server.on("/", []() { server.send_P(200, "text/html", INDEX_HTML); });
  server.on("/fb", handleFb);
  server.on("/vid", handleVid);
  server.on("/upload", HTTP_POST, uploadDone, uploadData);
  static const char *hk[] = {"Range"}; server.collectHeaders(hk, 1);
  server.onNotFound(notFound);
  server.begin();
  Serial.println("BeniOS Lite ready: join Wi-Fi 'BeniPC', open http://192.168.4.1");
}

void loop() {
  dns.processNextRequest();
  server.handleClient();
  if (pendingWall.length() && !ui_job_pending()) { ui_wall_request(pendingWall.c_str()); pendingWall = ""; }
  if (ui_job_pending()) ui_run_job();  // slow work (page fetch / download) runs after the frame was sent
  if (wst == 1) {
    if (WiFi.status() == WL_CONNECTED) {
      wst = 0;
      if (pendSsid.length()) { prefs.putString("ssid", pendSsid); prefs.putString("pass", pendPass); pendSsid = ""; }
    } else if (millis() - wstart > 20000) { wst = 3; pendSsid = ""; WiFi.disconnect(false); }
  }
  if (WiFi.status() == WL_CONNECTED && !timeSet) { configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.google.com"); timeSet = true; }
  if (!sdOk && millis() - lastSd > 5000) { lastSd = millis(); trySd(); }
  if (sdOk && SD.cardType() == CARD_NONE) sdOk = false;
}
