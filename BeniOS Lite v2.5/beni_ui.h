// BeniOS Lite - software-rendered desktop. Pure C++ (no Arduino calls): the ESP32 draws every pixel itself
// into a 480x272 4-bit framebuffer; the browser only shows the picture and sends mouse/keyboard input.
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <ctype.h>
#include <math.h>

// ---------------- hooks implemented by the sketch ----------------
struct FEnt { char name[36]; bool dir; unsigned size; };
void hw_scan_start(); int hw_scan_state(); int hw_scan_n();
void hw_scan_get(int i, char *ssid, int n, int *rssi, bool *sec);
void hw_connect(const char *ssid, const char *pass); void hw_forget(); int hw_conn_state();
void hw_sta_info(char *ssid, int n, char *ip, int m, int *rssi);
bool hw_sd_ok(); void hw_sd_info(unsigned *usedMB, unsigned *totalMB);
int hw_ls(const char *path, FEnt *out, int max);
int hw_read(const char *path, char *buf, int max);
bool hw_rm(const char *path);
int hw_fetch(const char *url, char *buf, int max, char *err, int en);
int hw_download(const char *url, const char *path, char *err, int en);
int hw_http(const char *method, const char *url, const char *hdrs, const char *body, char *buf, int max, int *code, char *err, int en);
bool hw_pref_get(const char *k, char *v, int n); void hw_pref_set(const char *k, const char *v);
int hw_read_at(const char *path, uint32_t off, char *buf, int n);
bool hw_write(const char *path, const char *data, int n);
bool hw_rename(const char *from, const char *to); bool hw_mkdir(const char *path); void hw_free(void *p);
void *hw_alloc(unsigned n);
void hw_time(char *o, int n); unsigned hw_uptime(); unsigned hw_heap(); int hw_clients();

// ---------------- framebuffer + primitives ----------------
#define FBW 480
#define FBH 272
#define TSZ 16
#define TCX (FBW / TSZ)
#define TCY (FBH / TSZ)
#define NTILES (TCX * TCY)
#define TASKH 18
static uint8_t FB[FBW * FBH / 2];
static const uint32_t PAL[16] = {0x04122e, 0x061a3f, 0x0b2a66, 0x0e3c94, 0x1556c4, 0x1e7bff, 0x4796ff, 0x6fb5ff,
                                 0xa9d3ff, 0xe8f2ff, 0xffffff, 0x8aa0c0, 0x3a4a66, 0xe5484d, 0xf5c542, 0x3ecf8e};
static int cx0 = 0, cy0 = 0, cx1 = FBW, cy1 = FBH;
static inline int imin(int a, int b) { return a < b ? a : b; }
static inline int imax(int a, int b) { return a > b ? a : b; }
static inline void pset(int x, int y, int c) {
  if (x < cx0 || x >= cx1 || y < cy0 || y >= cy1) return;
  uint8_t &b = FB[y * (FBW / 2) + (x >> 1)];
  b = (x & 1) ? (uint8_t)((b & 0xF0) | c) : (uint8_t)((b & 0x0F) | (c << 4));
}
static void fillRect(int x, int y, int w, int h, int c) {
  int x0 = imax(x, cx0), y0 = imax(y, cy0), x1 = imin(x + w, cx1), y1 = imin(y + h, cy1);
  for (int j = y0; j < y1; j++) {
    uint8_t *row = FB + j * (FBW / 2); int i = x0;
    if (i < x1 && (i & 1)) { row[i >> 1] = (row[i >> 1] & 0xF0) | c; i++; }
    int n = (x1 - i) >> 1;
    if (n > 0) { memset(row + (i >> 1), (c << 4) | c, n); i += n * 2; }
    if (i < x1) row[i >> 1] = (row[i >> 1] & 0x0F) | (c << 4);
  }
}
static void box(int x, int y, int w, int h, int c) {
  fillRect(x, y, w, 1, c); fillRect(x, y + h - 1, w, 1, c); fillRect(x, y, 1, h, c); fillRect(x + w - 1, y, 1, h, c);
}
static void circ(int cx, int cy, int r, int c, bool fill) {
  for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) {
    int d = i * i + j * j;
    if (fill ? d <= r * r + r : (d <= r * r + r && d >= r * r - r)) pset(cx + i, cy + j, c);
  }
}
static const uint8_t FONT[] = {
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x5F,0x00,0x00,0x00,0x07,0x00,0x07,0x00,0x14,0x7F,0x14,0x7F,0x14,
0x24,0x2A,0x7F,0x2A,0x12,0x23,0x13,0x08,0x64,0x62,0x36,0x49,0x56,0x20,0x50,0x00,0x05,0x03,0x00,0x00,
0x00,0x1C,0x22,0x41,0x00,0x00,0x41,0x22,0x1C,0x00,0x2A,0x1C,0x7F,0x1C,0x2A,0x08,0x08,0x3E,0x08,0x08,
0x00,0x50,0x30,0x00,0x00,0x08,0x08,0x08,0x08,0x08,0x00,0x60,0x60,0x00,0x00,0x20,0x10,0x08,0x04,0x02,
0x3E,0x51,0x49,0x45,0x3E,0x00,0x42,0x7F,0x40,0x00,0x42,0x61,0x51,0x49,0x46,0x21,0x41,0x45,0x4B,0x31,
0x18,0x14,0x12,0x7F,0x10,0x27,0x45,0x45,0x45,0x39,0x3C,0x4A,0x49,0x49,0x30,0x01,0x71,0x09,0x05,0x03,
0x36,0x49,0x49,0x49,0x36,0x06,0x49,0x49,0x29,0x1E,0x00,0x36,0x36,0x00,0x00,0x00,0x56,0x36,0x00,0x00,
0x08,0x14,0x22,0x41,0x00,0x14,0x14,0x14,0x14,0x14,0x00,0x41,0x22,0x14,0x08,0x02,0x01,0x51,0x09,0x06,
0x32,0x49,0x79,0x41,0x3E,0x7E,0x11,0x11,0x11,0x7E,0x7F,0x49,0x49,0x49,0x36,0x3E,0x41,0x41,0x41,0x22,
0x7F,0x41,0x41,0x22,0x1C,0x7F,0x49,0x49,0x49,0x41,0x7F,0x09,0x09,0x09,0x01,0x3E,0x41,0x49,0x49,0x7A,
0x7F,0x08,0x08,0x08,0x7F,0x00,0x41,0x7F,0x41,0x00,0x20,0x40,0x41,0x3F,0x01,0x7F,0x08,0x14,0x22,0x41,
0x7F,0x40,0x40,0x40,0x40,0x7F,0x02,0x0C,0x02,0x7F,0x7F,0x04,0x08,0x10,0x7F,0x3E,0x41,0x41,0x41,0x3E,
0x7F,0x09,0x09,0x09,0x06,0x3E,0x41,0x51,0x21,0x5E,0x7F,0x09,0x19,0x29,0x46,0x46,0x49,0x49,0x49,0x31,
0x01,0x01,0x7F,0x01,0x01,0x3F,0x40,0x40,0x40,0x3F,0x1F,0x20,0x40,0x20,0x1F,0x3F,0x40,0x38,0x40,0x3F,
0x63,0x14,0x08,0x14,0x63,0x07,0x08,0x70,0x08,0x07,0x61,0x51,0x49,0x45,0x43,0x00,0x7F,0x41,0x41,0x00,
0x02,0x04,0x08,0x10,0x20,0x00,0x41,0x41,0x7F,0x00,0x04,0x02,0x01,0x02,0x04,0x40,0x40,0x40,0x40,0x40,
0x00,0x01,0x02,0x04,0x00,0x20,0x54,0x54,0x54,0x78,0x7F,0x48,0x44,0x44,0x38,0x38,0x44,0x44,0x44,0x20,
0x38,0x44,0x44,0x48,0x7F,0x38,0x54,0x54,0x54,0x18,0x08,0x7E,0x09,0x01,0x02,0x0C,0x52,0x52,0x52,0x3E,
0x7F,0x08,0x04,0x04,0x78,0x00,0x44,0x7D,0x40,0x00,0x20,0x40,0x44,0x3D,0x00,0x7F,0x10,0x28,0x44,0x00,
0x00,0x41,0x7F,0x40,0x00,0x7C,0x04,0x18,0x04,0x78,0x7C,0x08,0x04,0x04,0x78,0x38,0x44,0x44,0x44,0x38,
0x7C,0x14,0x14,0x14,0x08,0x08,0x14,0x14,0x18,0x7C,0x7C,0x08,0x04,0x04,0x08,0x48,0x54,0x54,0x54,0x20,
0x04,0x3F,0x44,0x40,0x20,0x3C,0x40,0x40,0x20,0x7C,0x1C,0x20,0x40,0x20,0x1C,0x3C,0x40,0x30,0x40,0x3C,
0x44,0x28,0x10,0x28,0x44,0x0C,0x50,0x50,0x50,0x3C,0x44,0x64,0x54,0x4C,0x44,0x00,0x08,0x36,0x41,0x00,
0x00,0x00,0x7F,0x00,0x00,0x00,0x41,0x36,0x08,0x00,0x10,0x08,0x08,0x10,0x08};
static void drawChar(int x, int y, unsigned char ch, int c) {
  if (x + 5 <= cx0 || x >= cx1 || y + 7 <= cy0 || y >= cy1) return;
  if (ch < 32 || ch > 126) ch = '?';
  const uint8_t *g = FONT + (ch - 32) * 5;
  for (int i = 0; i < 5; i++) for (int j = 0; j < 7; j++) if (g[i] & (1 << j)) pset(x + i, y + j, c);
}
static void drawText(int x, int y, const char *s, int c, int maxw = 9999) {
  for (; *s && maxw >= 6; s++, x += 6, maxw -= 6) drawChar(x, y, (unsigned char)*s, c);
}
static void cpy(char *d, const char *s, int n) { strncpy(d, s, n - 1); d[n - 1] = 0; }

// ---------------- UI state ----------------
enum { A_WIFI, A_WEB, A_FILES, A_STORE, A_SYS, A_AI, A_MAIL, A_VIDEO, A_VIEW, A_BAPP, NAPP };
static const char *APPNAME[NAPP] = {"Wi-Fi", "Browser", "Files", "App Store", "System", "AI", "B-mail", "Video", "Viewer", "App"};
struct Win { bool open, min, max; int x, y, w, h, px, py, pw, ph; };
static Win WN[NAPP];
static int zord[NAPP], nz = 0;
static const int DEF[NAPP][4] = {{112, 10, 300, 204}, {112, 6, 364, 240}, {112, 18, 290, 204}, {112, 12, 340, 220}, {112, 30, 270, 176},
                                 {112, 10, 360, 232}, {112, 10, 360, 232}, {112, 30, 300, 130}, {112, 14, 360, 224}, {130, 40, 220, 140}};
enum { ACT_NONE, ACT_FOCUS, ACT_CLOSE, ACT_MIN, ACT_MAX, ACT_DRAG, ACT_LAUNCH, ACT_START, ACT_TASK, ACT_FLD,
       ACT_WSCAN, ACT_WPICK, ACT_WCONN, ACT_WFORGET, ACT_WBACK, ACT_WGO, ACT_WHOME, ACT_LINK,
       ACT_FENT, ACT_FDEL, ACT_FREF, ACT_SDEST, ACT_SGET, ACT_SCAT, ACT_SCATGET, ACT_BAPP,
       ACT_AISEND, ACT_AICLR, ACT_AICFG, ACT_AISAVE, ACT_MTAB, ACT_MREF, ACT_MOPEN, ACT_MSEND, ACT_MSAVE, ACT_MPRESET, ACT_VPLAY, ACT_VSAMPLE, ACT_BGPICK, ACT_BGDEF, ACT_BGSET, ACT_BGBACK,
       ACT_FPRESS, ACT_DPRESS, ACT_DFILE, ACT_FNEW, ACT_FMK, ACT_MAUTO, ACT_MPROTO };
struct Hit { int16_t x, y, w, h; uint8_t act, win; int16_t arg; };
static Hit HITS[200]; static int nh = 0, curWin = 255;
static int mx = 0, my = 0; static bool dirty = true, menuOpen = false;
static int dragApp = -1, dragDx = 0, dragDy = 0, SCRL[NAPP];
enum { F_SSID, F_PASS, F_URL, F_SURL, F_SNAME, F_CAT, F_AIKEY, F_AIMODEL, F_AIIN, F_MUSER, F_MPASS, F_MPOP, F_MSMTP, F_MTO, F_MSUB, F_MBODY, F_VURL, F_FNAME, F_BAPP, NF };
struct Fld { char b[140]; int n; };
static Fld FL[NF]; static int focusF = -1;
static const int FOWN[NF] = {A_WIFI, A_WIFI, A_WEB, A_STORE, A_STORE, A_STORE, A_AI, A_AI, A_AI, A_MAIL, A_MAIL, A_MAIL, A_MAIL, A_MAIL, A_MAIL, A_MAIL, A_VIDEO, A_FILES, A_BAPP};
static void addHit(int x, int y, int w, int h, int act, int arg) {
  int x0 = imax(x, cx0), y0 = imax(y, cy0), x1 = imin(x + w, cx1), y1 = imin(y + h, cy1);
  if (x1 <= x0 || y1 <= y0 || nh >= 200) return;
  HITS[nh++] = {(int16_t)x0, (int16_t)y0, (int16_t)(x1 - x0), (int16_t)(y1 - y0), (uint8_t)act, (uint8_t)curWin, (int16_t)arg};
}
static bool over(int x, int y, int w, int h) { return mx >= x && mx < x + w && my >= y && my < y + h; }
static void drawBtn(int x, int y, int w, int h, const char *l, int act, int arg, int col = 5) {
  bool hv = over(x, y, w, h) && over(imax(x, cx0), imax(y, cy0), imin(x + w, cx1) - imax(x, cx0), imin(y + h, cy1) - imax(y, cy0));
  fillRect(x, y, w, h, hv ? 6 : col);
  int tw = strlen(l) * 6; drawText(x + (w - tw) / 2, y + (h - 7) / 2, l, 10);
  addHit(x, y, w, h, act, arg);
}
static void drawField(int x, int y, int w, int id, bool mask = false) {
  fillRect(x, y, w, 12, 0); box(x, y, w, 12, focusF == id ? 7 : 4);
  Fld &f = FL[id]; int mc = (w - 6) / 6, st = imax(0, f.n - mc + 1);
  for (int i = st, px = x + 3; i < f.n; i++, px += 6) drawChar(px, y + 2, mask ? '*' : f.b[i], 10);
  if (focusF == id && ((hw_uptime() * 2) & 1) == 0) fillRect(x + 3 + (f.n - st) * 6, y + 2, 1, 8, 8);
  addHit(x, y, w, 12, ACT_FLD, id);
}
static void fldSet(int id, const char *s) { cpy(FL[id].b, s, sizeof FL[id].b); FL[id].n = strlen(FL[id].b); }

// ---------------- URL helpers ----------------
static void urlEnc(const char *s, char *o, int on) {
  int w = 0;
  for (; *s && w < on - 4; s++) {
    unsigned char c = *s;
    if (isalnum(c) || c == '-' || c == '_' || c == '.') o[w++] = c;
    else if (c == ' ') o[w++] = '+';
    else { snprintf(o + w, 4, "%%%02X", c); w += 3; }
  }
  o[w] = 0;
}
static void normUrl(const char *in, char *out, int on) {
  while (*in == ' ') in++;
  if (!strncasecmp(in, "http://", 7) || !strncasecmp(in, "https://", 8)) { cpy(out, in, on); return; }
  if (!strchr(in, ' ') && strchr(in, '.')) { snprintf(out, on, "https://%s", in); return; }
  char q[100]; urlEnc(in, q, sizeof q); snprintf(out, on, "https://html.duckduckgo.com/html/?q=%s", q);
}
static void resolveUrl(const char *base, const char *href, char *out, int on) {
  out[0] = 0; while (*href == ' ') href++;
  if (!*href || *href == '#' || !strncasecmp(href, "javascript:", 11) || !strncasecmp(href, "mailto:", 7) || !strncasecmp(href, "tel:", 4)) return;
  if (!strncasecmp(href, "http://", 7) || !strncasecmp(href, "https://", 8)) { cpy(out, href, on); return; }
  const char *p = strstr(base, "://"); if (!p) return; p += 3;
  const char *sl = strchr(p, '/'), *qm = strchr(p, '?');
  if (sl && qm && qm < sl) sl = NULL;
  int ol = sl ? (int)(sl - base) : (qm ? (int)(qm - base) : (int)strlen(base));
  if (href[0] == '/' && href[1] == '/') snprintf(out, on, "%.*s%s", (int)(p - base - 2), base, href);
  else if (href[0] == '/') snprintf(out, on, "%.*s%s", ol, base, href);
  else if (href[0] == '?') snprintf(out, on, "%.*s%s", qm ? (int)(qm - base) : (int)strlen(base), base, href);
  else {
    if (href[0] == '.' && href[1] == '/') href += 2;
    const char *end = qm ? qm : base + strlen(base), *ls = end;
    if (!sl) snprintf(out, on, "%.*s/%s", ol, base, href);
    else { while (ls > sl && *(ls - 1) != '/') ls--; snprintf(out, on, "%.*s%s", (int)(ls - base), base, href); }
  }
}
static bool isFileUrl(const char *u) {
  char t[200]; cpy(t, u, sizeof t); char *q = strchr(t, '?'); if (q) *q = 0;
  const char *e = strrchr(t, '.'); if (!e || strchr(e, '/')) return false;
  static const char *X[] = {".bapp", ".zip", ".bin", ".pdf", ".png", ".jpg", ".jpeg", ".gif", ".mp3", ".wav", ".txt", ".tar", ".gz", ".csv", ".json"};
  for (auto x : X) if (!strcasecmp(e, x)) return true;
  return false;
}

// ---------------- HTML -> text (in place) ----------------
#define PAGEMAX 36000
#define MAXL 160
static char *pageBuf = NULL; static int pageLen = 0;
static char linkPool[7000]; static uint16_t linkOff[MAXL]; static int linkN = 0, linkUsed = 0;
static char curUrl[200] = "", pageTitle[48] = "";
static char hist[8][160]; static int hn = 0;
static const char HOME[] =
  "<title>BeniBrowse</title><h1>BeniBrowse</h1><p>A tiny browser drawn by your ESP32-S3. Type an address or search words in the bar above and press Enter."
  "<p>Pages are shown as text; links are clickable. Links to files (zip, pdf, bapp...) are saved to the SD card (/downloads)."
  "<p>Quick links:<ul><li><a href=\"https://html.duckduckgo.com/html/\">DuckDuckGo search</a>"
  "<li><a href=\"https://en.wikipedia.org/wiki/Main_Page\">Wikipedia</a><li><a href=\"https://text.npr.org/\">NPR text news</a>"
  "<li><a href=\"https://example.com/\">example.com</a><li><a href=\"https://lite.cnn.com/\">CNN lite</a></ul>";
static bool ciAt(const char *s, const char *w) { for (; *w; s++, w++) if (tolower((unsigned char)*s) != *w) return false; return true; }
static int ciFind(const char *b, int n, int from, const char *w) {
  int l = strlen(w); for (int i = from; i + l <= n; i++) if (ciAt(b + i, w)) return i; return -1;
}
static bool getAttr(const char *t, int n, const char *name, char *out, int on) {
  int l = strlen(name);
  for (int i = 0; i + l < n; i++) {
    if ((i == 0 || t[i - 1] == ' ' || t[i - 1] == '\n' || t[i - 1] == '\t') && ciAt(t + i, name) && t[i + l] == '=') {
      int p = i + l + 1; char q = 0; if (t[p] == '"' || t[p] == '\'') q = t[p++];
      int w = 0;
      while (p < n && w < on - 1 && (q ? t[p] != q : (t[p] != ' ' && t[p] != '>'))) {
        if (t[p] == '&' && !strncmp(t + p, "&amp;", 5)) { out[w++] = '&'; p += 5; } else out[w++] = t[p++];
      }
      out[w] = 0; return true;
    }
  }
  return false;
}
static bool noLinks = false;
static int convertHtml(char *b, int n, const char *base) {
  linkN = 0; linkUsed = 0; pageTitle[0] = 0;
  int r = 0, w = 0; bool lastSp = true, inLink = false;
  static const char *LAT = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
  auto nl = [&](int k) {
    if (w == 0) return;
    while (w > 0 && b[w - 1] == ' ') w--;
    int have = 0, i = w - 1; while (i >= 0 && b[i] == '\n') { have++; i--; }
    while (have < k) { b[w++] = '\n'; have++; }
    lastSp = true;
  };
  while (r < n) {
    unsigned char c = b[r];
    if (c == '<') {
      if (!strncmp(b + r, "<!--", 4)) { int e = ciFind(b, n, r + 4, "-->"); r = e < 0 ? n : e + 3; continue; }
      int e = r + 1; while (e < n && b[e] != '>') e++;
      int p = r + 1; bool cl = b[p] == '/'; if (cl) p++;
      char nm[10]; int k = 0; while (p < e && k < 9 && (isalnum((unsigned char)b[p]))) nm[k++] = tolower(b[p++]); nm[k] = 0;
      int tl = e - r;
      if (!cl && (!strcmp(nm, "script") || !strcmp(nm, "style") || !strcmp(nm, "title") || !strcmp(nm, "head") || !strcmp(nm, "svg"))) {
        char endt[12]; snprintf(endt, sizeof endt, "</%s", nm);
        int f = ciFind(b, n, e + 1, endt);
        if (!strcmp(nm, "title") && f > 0) { int m = 0; for (int i = e + 1; i < f && m < 47; i++) if ((unsigned char)b[i] >= 32 && (unsigned char)b[i] < 127) pageTitle[m++] = b[i]; pageTitle[m] = 0; }
        if (!strcmp(nm, "head")) { r = e + 1; continue; }
        r = f < 0 ? n : f; continue;
      }
      if (!strcmp(nm, "br")) nl(1);
      else if (!strcmp(nm, "p") || !strcmp(nm, "h1") || !strcmp(nm, "h2") || !strcmp(nm, "h3") || !strcmp(nm, "table") || !strcmp(nm, "ul") || !strcmp(nm, "ol") || !strcmp(nm, "blockquote")) nl(2);
      else if (!strcmp(nm, "div") || !strcmp(nm, "tr") || !strcmp(nm, "hr") || !strcmp(nm, "h4") || !strcmp(nm, "h5") || !strcmp(nm, "form") || !strcmp(nm, "section") || !strcmp(nm, "article") || !strcmp(nm, "header") || !strcmp(nm, "footer") || !strcmp(nm, "nav") || !strcmp(nm, "pre") || !strcmp(nm, "dd") || !strcmp(nm, "dt")) nl(1);
      else if (!strcmp(nm, "li")) { if (!cl) { nl(1); b[w++] = '*'; b[w++] = ' '; lastSp = true; } }
      else if (!strcmp(nm, "td") || !strcmp(nm, "th")) { if (!lastSp) { b[w++] = ' '; lastSp = true; } }
      else if (!strcmp(nm, "a")) {
        if (!cl) {
          char h[200], u[200];
          if (!noLinks && getAttr(b + r, tl, "href", h, sizeof h) && linkN < MAXL) {
            resolveUrl(base, h, u, sizeof u); int ul = strlen(u);
            if (ul && linkUsed + ul + 1 < (int)sizeof linkPool) {
              linkOff[linkN] = linkUsed; memcpy(linkPool + linkUsed, u, ul + 1); linkUsed += ul + 1;
              b[w++] = 1; b[w++] = (linkN & 0x7F) | 0x80; b[w++] = (linkN >> 7) | 0x80; linkN++; inLink = true;
            }
          }
        } else if (inLink) { b[w++] = 2; inLink = false; }
      }
      r = e + 1; continue;
    }
    if (c == '&') {
      int e = r + 1; while (e < n && e < r + 9 && b[e] != ';' && b[e] != ' ' && b[e] != '<') e++;
      char o = ' ';
      if (b[e] == ';') {
        if (!strncmp(b + r, "&amp;", 5)) o = '&'; else if (!strncmp(b + r, "&lt;", 4)) o = '<'; else if (!strncmp(b + r, "&gt;", 4)) o = '>';
        else if (!strncmp(b + r, "&quot;", 6)) o = '"'; else if (!strncmp(b + r, "&apos;", 6)) o = '\''; else if (!strncmp(b + r, "&nbsp;", 6)) o = ' ';
        else if (b[r + 1] == '#') { int v = (b[r + 2] == 'x' || b[r + 2] == 'X') ? (int)strtol(b + r + 3, 0, 16) : atoi(b + r + 2); o = (v >= 32 && v < 127) ? v : (v == 8217 || v == 8216) ? '\'' : (v == 8220 || v == 8221) ? '"' : (v == 8211 || v == 8212) ? '-' : (v >= 0xC0 && v <= 0xFF) ? LAT[v - 0xC0] : (v == 0x151 ? 'o' : v == 0x171 ? 'u' : v == 0x150 ? 'O' : v == 0x170 ? 'U' : '?'); }
        else o = '?';
        r = e + 1;
      } else { o = '&'; r++; }
      if (o == ' ') { if (!lastSp) { b[w++] = ' '; lastSp = true; } } else { b[w++] = o; lastSp = false; }
      continue;
    }
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n') { r++; if (!lastSp && w > 0) { b[w++] = ' '; lastSp = true; } continue; }
    if (c >= 0x80) {  // UTF-8 -> ASCII
      int cp = 0, ln = 1;
      if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; ln = 2; } else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; ln = 3; } else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; ln = 4; }
      for (int i = 1; i < ln && r + i < n; i++) cp = (cp << 6) | (b[r + i] & 0x3F);
      r += ln; char o = '?';
      if (cp >= 0xC0 && cp <= 0xFF) o = LAT[cp - 0xC0];
      else if (cp == 0x151) o = 'o'; else if (cp == 0x171) o = 'u'; else if (cp == 0x150) o = 'O'; else if (cp == 0x170) o = 'U';
      else if (cp == 0x2019 || cp == 0x2018) o = '\''; else if (cp == 0x201C || cp == 0x201D) o = '"'; else if (cp == 0x2013 || cp == 0x2014) o = '-';
      else if (cp == 0x2022) o = '*'; else if (cp == 0xA0) o = ' ';
      if (o == ' ') { if (!lastSp && w > 0) { b[w++] = ' '; lastSp = true; } } else { b[w++] = o; lastSp = false; }
      continue;
    }
    if (c < 32) { r++; continue; }
    b[w++] = c; lastSp = false; r++;
  }
  b[w] = 0; return w;
}

// ---------------- rich text view (wrapping, links, scrollbar) ----------------
static int drawRich(const char *t, int n, int x, int y, int w, int h, int scroll, int *total, bool links) {
  int cols = imax(1, (w - 6) / 6), rows = h / 9, li = 0, i = 0, curLink = -1;
  while (i < n) {
    int start = i, j = i, col = 0, lastSp = -1, brk = -1;
    while (j < n) {
      unsigned char c = t[j];
      if (c == 1) { j += 3; continue; }
      if (c == 2) { j++; continue; }
      if (c == '\n') break;
      if (col == cols) { brk = lastSp >= start ? lastSp : j; break; }
      if (c == ' ') lastSp = j;
      col++; j++;
    }
    int end = brk >= 0 ? brk : j, next = brk >= 0 ? (t[brk] == ' ' ? brk + 1 : brk) : (j < n ? j + 1 : n);
    bool vis = li >= scroll && li < scroll + rows;
    int px = x + 3, py = y + (li - scroll) * 9 + 1, runX = -1;
    for (int k = start; k < end; k++) {
      unsigned char c = t[k];
      if (c == 1) { curLink = ((t[k + 1] & 0x7F)) | ((t[k + 2] & 0x7F) << 7); k += 2; if (vis) runX = px; continue; }
      if (c == 2) { if (vis && runX >= 0 && links) addHit(runX, py, px - runX, 9, ACT_LINK, curLink); curLink = -1; runX = -1; continue; }
      if (vis) {
        if (curLink >= 0) { drawChar(px, py, c, 7); fillRect(px, py + 8, 6, 1, 7); } else drawChar(px, py, c, 9);
      }
      px += 6;
    }
    if (vis && curLink >= 0 && runX < 0 && start < end) { /* link continues from previous line */
      int rx = x + 3; if (links) addHit(rx, py, px - rx, 9, ACT_LINK, curLink);
    } else if (vis && curLink >= 0 && runX >= 0 && links) { addHit(runX, py, px - runX, 9, ACT_LINK, curLink); }
    li++; i = next;
  }
  if (total) *total = li;
  if (li > rows) {
    fillRect(x + w - 4, y, 4, h, 2);
    int th = imax(8, h * rows / li), ty = y + (h - th) * imin(scroll, li - rows) / imax(1, li - rows);
    fillRect(x + w - 4, ty, 4, th, 6);
  }
  return li;
}
static int clampScroll(int s, int total, int rows) { int m = imax(0, total - rows); return s < 0 ? 0 : s > m ? m : s; }

// ---------------- jobs (run after the frame is sent) ----------------
enum { J_NONE, J_FETCH, J_DL, J_CAT, J_DLLINK, J_AI, J_MLIST, J_MGET, J_MSEND, J_WALL };
static int job = J_NONE; static char jobUrl[200], jobPath[120], wmsg[100] = "", smsg[100] = "";

// ---------------- apps: window management ----------------
static void raiseWin(int a) {
  int k = 0; for (int i = 0; i < nz; i++) if (zord[i] != a) zord[k++] = zord[i];
  nz = k; zord[nz++] = a;
}
static void openApp(int a) {
  Win &w = WN[a];
  if (!w.open) { w.open = true; w.min = false; w.max = false; w.x = DEF[a][0]; w.y = DEF[a][1]; w.w = DEF[a][2]; w.h = DEF[a][3]; zord[nz++] = a; }
  w.min = false; raiseWin(a);
}
static void closeApp(int a) {
  WN[a].open = false; int k = 0; for (int i = 0; i < nz; i++) if (zord[i] != a) zord[k++] = zord[i]; nz = k;
  if (focusF >= 0 && FOWN[focusF] == a) focusF = -1;
}
static int topApp() { for (int i = nz - 1; i >= 0; i--) if (!WN[zord[i]].min) return zord[i]; return -1; }

// ---------------- Wi-Fi app ----------------
static int wsel = -1;
static void drawWifi(int x, int y, int w, int h) {
  char s[80], ip[24], ss[36]; int rs = 0, cs = hw_conn_state(); hw_sta_info(ss, sizeof ss, ip, sizeof ip, &rs);
  if (cs == 2) snprintf(s, sizeof s, "Online: %.20s  %s", ss, ip); else if (cs == 1) snprintf(s, sizeof s, "Connecting...");
  else if (cs == 3) snprintf(s, sizeof s, "Failed - check password"); else snprintf(s, sizeof s, "Not connected to a network");
  drawText(x + 4, y + 4, s, cs == 2 ? 15 : cs == 3 ? 13 : cs == 1 ? 14 : 11, w - 8);
  drawBtn(x + 4, y + 16, 48, 12, hw_scan_state() == 1 ? "..." : "Scan", ACT_WSCAN, 0);
  drawBtn(x + 56, y + 16, 48, 12, "Forget", ACT_WFORGET, 0, 12);
  int top = y + 32, bot = y + h - 50, rows = (bot - top) / 12, n = hw_scan_n();
  fillRect(x + 2, top, w - 4, bot - top, 0);
  SCRL[A_WIFI] = clampScroll(SCRL[A_WIFI], n, rows);
  if (n == 0) drawText(x + 8, top + 6, hw_scan_state() == 1 ? "Scanning..." : "No networks. Press Scan.", 11);
  for (int r = 0; r < rows; r++) {
    int i = SCRL[A_WIFI] + r; if (i >= n) break;
    char sd[36]; int rr; bool sec; hw_scan_get(i, sd, sizeof sd, &rr, &sec);
    int ry = top + r * 12; bool hv = over(x + 2, ry, w - 4, 12);
    if (hv || i == wsel) fillRect(x + 2, ry, w - 4, 12, i == wsel ? 3 : 2);
    for (int b = 0; b < 4; b++) fillRect(x + 6 + b * 3, ry + 9 - b * 2 - 1, 2, b * 2 + 2, rr > -85 + b * 10 ? 7 : 12);
    drawText(x + 24, ry + 2, sd, 9, w - 60);
    if (sec) { fillRect(x + w - 20, ry + 5, 7, 5, 14); box(x + w - 19, ry + 2, 5, 4, 14); }
    addHit(x + 2, ry, w - 4, 12, ACT_WPICK, i);
  }
  int fy = y + h - 44;
  drawText(x + 4, fy + 2, "SSID", 8); drawField(x + 40, fy, w - 46, F_SSID);
  drawText(x + 4, fy + 17, "Pass", 8); drawField(x + 40, fy + 15, w - 128, F_PASS, true);
  drawBtn(x + w - 84, fy + 15, 78, 12, "Connect", ACT_WCONN, 0);
  drawText(x + 4, fy + 31, "Leave pass empty for open networks", 11);
}
static void wifiConnect() {
  if (FL[F_SSID].n == 0) return;
  hw_connect(FL[F_SSID].b, FL[F_PASS].b);
}

// ---------------- Browser ----------------
static void showText(const char *msg) {
  if (!pageBuf) return;
  snprintf(pageBuf, 400, "%s", msg); pageLen = convertHtml(pageBuf, strlen(pageBuf), curUrl);
}
static void nav(const char *in, bool push) {
  char u[200]; normUrl(in, u, sizeof u);
  if (isFileUrl(u) && !strstr(u, ".txt")) { cpy(jobUrl, u, sizeof jobUrl); job = J_DLLINK; snprintf(wmsg, sizeof wmsg, "Saving file to SD..."); return; }
  if (push && curUrl[0]) { if (hn == 8) { memmove(hist[0], hist[1], 7 * 160); hn--; } cpy(hist[hn++], curUrl, 160); }
  cpy(jobUrl, u, sizeof jobUrl); job = J_FETCH; snprintf(wmsg, sizeof wmsg, "Loading %.70s ...", u); fldSet(F_URL, u);
}
static void drawWeb(int x, int y, int w, int h) {
  drawBtn(x + 3, y + 3, 14, 12, "<", ACT_WBACK, 0, hn ? 5 : 12);
  drawBtn(x + 19, y + 3, 14, 12, "H", ACT_WHOME, 0);
  drawField(x + 36, y + 3, w - 80, F_URL); drawBtn(x + w - 40, y + 3, 36, 12, "Go", ACT_WGO, 0);
  int ty = y + 18, th = h - 18 - 11;
  fillRect(x, ty, w, th, 1);
  int total = 0; drawRich(pageBuf ? pageBuf : "", pageBuf ? pageLen : 0, x, ty, w, th, SCRL[A_WEB], &total, true);
  SCRL[A_WEB] = clampScroll(SCRL[A_WEB], total, th / 9);
  fillRect(x, y + h - 11, w, 11, 2); drawText(x + 4, y + h - 9, wmsg[0] ? wmsg : (pageTitle[0] ? pageTitle : curUrl), 8, w - 8);
}
static void webGo() { if (FL[F_URL].n) nav(FL[F_URL].b, true); }

// ---------------- Files / Viewer / BApp ----------------
static FEnt FE[48]; static int fcnt = 0, delArm = -1; static char fpath[110] = "/"; static bool fsd = false;
static char viewBuf[8200], viewName[40]; static int viewLen = 0;
static char bappBuf[6200]; static int bappLen = 0; static char bappTitle[32] = "App";
static int feCmp(const void *a, const void *b) {
  const FEnt *p = (const FEnt *)a, *q = (const FEnt *)b; if (p->dir != q->dir) return q->dir - p->dir; return strcasecmp(p->name, q->name);
}
static void loadDir() { fcnt = hw_ls(fpath, FE, 48); if (fcnt < 0) fcnt = 0; qsort(FE, fcnt, sizeof(FEnt), feCmp); SCRL[A_FILES] = 0; delArm = -1; }
static void sanitize(char *b, int n) { for (int i = 0; i < n; i++) { unsigned char c = b[i]; if (c == '\r' || c == '\t') b[i] = ' '; else if (c != '\n' && (c < 32 || c > 126)) b[i] = '?'; } }
static void bappStart();
static void openBapp(const char *path) {
  bappLen = hw_read(path, bappBuf, 6000); if (bappLen < 0) { snprintf(smsg, sizeof smsg, "Cannot read %s", path); return; }
  sanitize(bappBuf, bappLen); strcpy(bappTitle, "App"); int ww = 220, hh = 140;
  for (char *p = bappBuf; p && *p;) {
    char *e = strchr(p, '\n'); if (!strncmp(p, "title ", 6)) { int l = e ? (int)(e - p - 6) : (int)strlen(p + 6); l = imin(l, 30); memcpy(bappTitle, p + 6, l); bappTitle[l] = 0; }
    if (!strncmp(p, "size ", 5)) sscanf(p + 5, "%d %d", &ww, &hh);
    p = e ? e + 1 : NULL;
  }
  bool was = WN[A_BAPP].open; if (was) closeApp(A_BAPP);
  bappStart(); openApp(A_BAPP); WN[A_BAPP].w = imax(120, imin(ww, FBW - 4)) + 2; WN[A_BAPP].h = imax(60, imin(hh, FBH - TASKH - 4)) + 16;
}
void ui_wall_request(const char *path);
static void openFile(const char *path) {
  const char *e = strrchr(path, '.');
  if (e && !strcasecmp(e, ".bapp")) { openBapp(path); return; }
  if (e && !strcasecmp(e, ".bmp")) { ui_wall_request(path); snprintf(smsg, sizeof smsg, "Setting background..."); return; }
  viewLen = hw_read(path, viewBuf, 8000); if (viewLen < 0) { snprintf(smsg, sizeof smsg, "Cannot read file"); return; }
  sanitize(viewBuf, viewLen); cpy(viewName, strrchr(path, '/') ? strrchr(path, '/') + 1 : path, sizeof viewName); SCRL[A_VIEW] = 0; openApp(A_VIEW);
}
// ---- desktop files (/desktop on the SD card) + drag & drop ----
static FEnt DK[15]; static int ndk = 0; static bool fnaming = false;
static char dndPath[150] = "", dndName[40] = ""; static bool dndPend = false, dndOn = false; static int dndX = 0, dndY = 0, pendAct = 0, pendArg = 0;
static void joinPath(char *o, int on, const char *dir, const char *name) { snprintf(o, on, "%s%s%s", dir, strcmp(dir, "/") ? "/" : "", name); }
static void loadDesk() { ndk = hw_sd_ok() ? hw_ls("/desktop", DK, 15) : 0; if (ndk < 0) ndk = 0; qsort(DK, ndk, sizeof(FEnt), feCmp); }
static void drawFileIcon(const FEnt &f, int x, int y) {
  const char *e = strrchr(f.name, '.');
  if (f.dir) { fillRect(x + 1, y + 5, 10, 4, 14); fillRect(x + 1, y + 8, 22, 14, 14); fillRect(x + 1, y + 11, 22, 1, 4); }
  else if (e && !strcasecmp(e, ".bapp")) { fillRect(x, y, 24, 24, 4); box(x, y, 24, 24, 7); fillRect(x + 4, y + 5, 16, 3, 10); fillRect(x + 4, y + 10, 16, 10, 10); fillRect(x + 6, y + 12, 5, 2, 4); }
  else if (e && (!strcasecmp(e, ".bmp") || !strcasecmp(e, ".jpg") || !strcasecmp(e, ".png") || !strcasecmp(e, ".gif"))) { fillRect(x + 1, y + 3, 22, 18, 10); fillRect(x + 3, y + 5, 18, 14, 5); circ(x + 8, y + 9, 2, 14, true); fillRect(x + 3, y + 15, 18, 4, 15); }
  else { fillRect(x + 5, y + 2, 14, 20, 10); for (int i = 0; i < 3; i++) fillRect(x + 8, y + 7 + i * 4, 8, 1, 4); }
}
static void drawDeskFiles() {
  curWin = 255;
  for (int i = 0; i < ndk; i++) {
    int ix = FBW - 58 - (i / 5) * 56, iy = 6 + (i % 5) * 46; if (over(ix, iy, 52, 42)) fillRect(ix, iy, 52, 42, 3);
    drawFileIcon(DK[i], ix + 14, iy + 3); char lb[10]; cpy(lb, DK[i].name, 9); int tw = strlen(lb) * 6;
    drawText(ix + (52 - tw) / 2 + 1, iy + 32, lb, 0); drawText(ix + (52 - tw) / 2, iy + 31, lb, 10); addHit(ix, iy, 52, 42, ACT_DPRESS, i);
  }
}
static void openPath(const char *p) { /* folder -> Files window, file -> open it */
  FEnt t[2]; (void)t; char dir[150]; cpy(dir, p, sizeof dir);
  FEnt probe[1]; int n = hw_ls(dir, probe, 1);
  if (n >= 0) { cpy(fpath, dir, sizeof fpath); loadDir(); openApp(A_FILES); } else openFile(p);
}
static void moveItem(const char *dst) {
  const char *nm = strrchr(dndPath, '/'); nm = nm ? nm + 1 : dndPath; char to[200]; joinPath(to, sizeof to, dst, nm);
  size_t sl = strlen(dndPath);
  if (!strcmp(to, dndPath)) { return; }
  if (!strncmp(to, dndPath, sl) && to[sl] == '/') { snprintf(smsg, sizeof smsg, "Cannot move a folder into itself"); return; }
  if (hw_rename(dndPath, to)) snprintf(smsg, sizeof smsg, "Moved %.20s", nm); else snprintf(smsg, sizeof smsg, "Move failed (name exists?)");
  loadDir(); loadDesk();
}
static Hit *hitAt(int x, int y) { for (int i = nh - 1; i >= 0; i--) { Hit &h = HITS[i]; if (x >= h.x && x < h.x + h.w && y >= h.y && y < h.y + h.h) return &h; } return NULL; }
static void doDrop() {
  Hit *h = hitAt(mx, my); char dst[150] = "";
  if (h && h->win == A_FILES) {
    if (h->act == ACT_FPRESS && h->arg < 0) { cpy(dst, fpath, sizeof dst); char *sl = strrchr(dst, '/'); if (sl == dst) strcpy(dst, "/"); else if (sl) *sl = 0; }
    else if (h->act == ACT_FPRESS && FE[h->arg].dir) joinPath(dst, sizeof dst, fpath, FE[h->arg].name);
    else cpy(dst, fpath, sizeof dst);
  } else if (!h || (h->win == 255 && h->act == ACT_DPRESS)) cpy(dst, "/desktop", sizeof dst);
  if (dst[0]) moveItem(dst);
}
static void drawFiles(int x, int y, int w, int h) {
  bool sd = hw_sd_ok(); if (sd != fsd) { fsd = sd; if (sd) { strcpy(fpath, "/"); loadDir(); } loadDesk(); }
  if (!sd) { drawText(x + 8, y + 10, "No SD card detected.", 14); drawText(x + 8, y + 24, "Wire: SCK 12  MISO 13  MOSI 11  CS 10", 9);
             drawText(x + 8, y + 36, "It is detected automatically.", 11); return; }
  drawText(x + 4, y + 5, fpath, 8, w - 128); drawBtn(x + w - 118, y + 3, 60, 12, "+Folder", ACT_FNEW, 0); drawBtn(x + w - 54, y + 3, 50, 12, "Refresh", ACT_FREF, 0);
  int ly = y + 18;
  if (fnaming) { drawText(x + 4, ly + 2, "Name", 8); drawField(x + 34, ly, w - 98, F_FNAME); drawBtn(x + w - 60, ly, 26, 12, "OK", ACT_FMK, 0); drawBtn(x + w - 32, ly, 26, 12, "x", ACT_FNEW, 0, 12); ly += 16; }
  bool up = strcmp(fpath, "/") != 0; int off = up ? 1 : 0, total = fcnt + off, rows = (y + h - 12 - ly) / 11;
  SCRL[A_FILES] = clampScroll(SCRL[A_FILES], total, rows);
  fillRect(x + 2, ly, w - 4, rows * 11, 0);
  if (total == 0) drawText(x + 8, ly + 6, "Empty folder", 11);
  for (int r = 0; r < rows; r++) {
    int k = SCRL[A_FILES] + r; if (k >= total) break;
    int ry = ly + r * 11; bool hv = over(x + 2, ry, w - 4, 11); bool tgt = dndOn && hv && (k < off || FE[k - off].dir);
    if (tgt) fillRect(x + 2, ry, w - 4, 11, 5); else if (hv) fillRect(x + 2, ry, w - 4, 11, 2);
    if (k < off) { drawText(x + 8, ry + 2, "[ .. ]", 7); addHit(x + 2, ry, w - 4, 11, ACT_FPRESS, -1); continue; }
    FEnt &f = FE[k - off];
    drawText(x + 8, ry + 2, f.dir ? "+" : " ", 14); drawText(x + 18, ry + 2, f.name, f.dir ? 14 : 9, w - 100);
    addHit(x + 2, ry, w - 20, 11, ACT_FPRESS, k - off);
    if (!f.dir) { char sz[16]; if (f.size >= 1048576) snprintf(sz, sizeof sz, "%.1fM", f.size / 1048576.0); else snprintf(sz, sizeof sz, "%uK", (f.size + 1023) / 1024); drawText(x + w - 20 - (int)strlen(sz) * 6, ry + 2, sz, 11); }
    fillRect(x + w - 16, ry + 1, 11, 9, delArm == k - off ? 13 : 12); drawText(x + w - 14, ry + 2, delArm == k - off ? "!" : "x", 10);
    addHit(x + w - 16, ry, 12, 11, ACT_FDEL, k - off);
  }
  if (smsg[0]) drawText(x + 4, y + h - 9, smsg, 14, w - 8); else drawText(x + 4, y + h - 9, "Drag items onto a folder or the desktop", 11, w - 8);
}
static void drawView(int x, int y, int w, int h) {
  fillRect(x, y, w, h, 1); int total = 0; drawRich(viewBuf, viewLen, x, y, w, h, SCRL[A_VIEW], &total, false); SCRL[A_VIEW] = clampScroll(SCRL[A_VIEW], total, h / 9);
}
// ---- BeniScript: tiny language for .bapp apps (variables a-z, strings $a-$z, functions, events) ----
static double BVAR[26]; static char BSTR[26][100]; static int bFieldVar = -1, bDepth = 0; static const char *sp;
static void skipws() { while (*sp == ' ' || *sp == '\t') sp++; }
static double exprCmp();
static double prim() {
  skipws(); char c = *sp;
  if (c == '(') { sp++; double v = exprCmp(); skipws(); if (*sp == ')') sp++; return v; }
  if (c == '-') { sp++; return -prim(); }
  if (c == '!') { sp++; return prim() == 0; }
  if (isdigit((unsigned char)c) || c == '.') { char *e; double v = strtod(sp, &e); if (e == sp) e++; sp = e; return v; }
  if (c == '$' && isalpha((unsigned char)sp[1])) { int i = tolower(sp[1]) - 'a'; sp += 2; return atof(BSTR[i]); }
  if (isalpha((unsigned char)c)) {
    const char *s = sp; while (isalpha((unsigned char)*sp)) sp++; int l = (int)(sp - s);
    if (l == 1) return BVAR[tolower(*s) - 'a'];
    if (l == 3 && !strncmp(s, "now", 3)) return hw_uptime();
    if (l == 3 && !strncmp(s, "rnd", 3)) return rand() / (RAND_MAX + 1.0);
    if (l == 3 && !strncmp(s, "int", 3)) return trunc(prim());
    if (l == 3 && !strncmp(s, "abs", 3)) return fabs(prim());
    return 0;
  }
  if (c) sp++; return 0;
}
static double mulE() { double v = prim(); for (;;) { skipws(); char c = *sp; if (c == '*') { sp++; v *= prim(); } else if (c == '/') { sp++; double d = prim(); v = d != 0 ? v / d : 0; } else if (c == '%') { sp++; double d = prim(); v = d != 0 ? fmod(v, d) : 0; } else return v; } }
static double addE() { double v = mulE(); for (;;) { skipws(); char c = *sp; if (c == '+') { sp++; v += mulE(); } else if (c == '-') { sp++; v -= mulE(); } else return v; } }
static double exprCmp() {
  double v = addE(); skipws();
  if (sp[0] == '=' && sp[1] == '=') { sp += 2; return v == addE(); } if (sp[0] == '!' && sp[1] == '=') { sp += 2; return v != addE(); }
  if (sp[0] == '<' && sp[1] == '=') { sp += 2; return v <= addE(); } if (sp[0] == '>' && sp[1] == '=') { sp += 2; return v >= addE(); }
  if (sp[0] == '<') { sp++; return v < addE(); } if (sp[0] == '>') { sp++; return v > addE(); }
  return v;
}
static void fmtNum(double v, char *o, int n) { if (v != v) snprintf(o, n, "nan"); else if (fabs(v) < 1e9 && v == floor(v)) snprintf(o, n, "%.0f", v); else snprintf(o, n, "%.6g", v); }
static void expandTpl(const char *s, int n, char *o, int on) {
  int w = 0;
  for (int i = 0; i < n && w < on - 1; i++) {
    if (s[i] == '{') {
      int j = i + 1; while (j < n && s[j] != '}') j++;
      if (j < n) {
        char t[100], r[100]; int l = imin(j - i - 1, 99); memcpy(t, s + i + 1, l); t[l] = 0;
        if (t[0] == '$' && isalpha((unsigned char)t[1]) && !t[2]) cpy(r, BSTR[tolower(t[1]) - 'a'], sizeof r); else { sp = t; fmtNum(exprCmp(), r, sizeof r); }
        for (char *q = r; *q && w < on - 1; q++) o[w++] = *q; i = j; continue;
      }
    }
    o[w++] = s[i];
  }
  o[w] = 0;
}
static void runScript(const char *s, int n);
static bool findFn(const char *name, const char **body, int *blen) {
  int nl = strlen(name);
  for (const char *p = bappBuf; p && *p;) {
    const char *e = strchr(p, '\n'); const char *end = e ? e : p + strlen(p);
    if (!strncmp(p, "fn ", 3) && !strncmp(p + 3, name, nl) && (p[3 + nl] == ' ' || p[3 + nl] == '=')) {
      const char *eq = (const char *)memchr(p, '=', end - p); if (eq) { *body = eq + 1; *blen = (int)(end - eq - 1); return true; }
    }
    p = e ? e + 1 : NULL;
  }
  return false;
}
static void runDirective(const char *kw) {
  int kl = strlen(kw);
  for (const char *p = bappBuf; p && *p;) {
    const char *e = strchr(p, '\n'); const char *end = e ? e : p + strlen(p);
    if (!strncmp(p, kw, kl) && p[kl] == ' ') runScript(p + kl + 1, (int)(end - p - kl - 1));
    p = e ? e + 1 : NULL;
  }
}
static void execStmt(const char *s0, int n) {
  while (n > 0 && (*s0 == ' ' || *s0 == '\t')) { s0++; n--; } while (n > 0 && (s0[n - 1] == ' ' || s0[n - 1] == '\t' || s0[n - 1] == '\r')) n--;
  if (n <= 0) return;
  char b[260]; int l = imin(n, 259); memcpy(b, s0, l); b[l] = 0;
  if (!strncmp(b, "if ", 3)) { char *c = strchr(b, ':'); if (!c) return; *c = 0; sp = b + 3; if (exprCmp() == 0) return; execStmt(c + 1, (int)strlen(c + 1)); return; }
  if (b[0] == '$' && isalpha((unsigned char)b[1])) {
    char *eq = strchr(b, '='); if (!eq) return; const char *t = eq + 1; if (*t == ' ') t++;
    char tmp[100]; expandTpl(t, (int)strlen(t), tmp, sizeof tmp); cpy(BSTR[tolower(b[1]) - 'a'], tmp, 100); return;
  }
  if (!strncmp(b, "app ", 4)) { const char *c = b + 4;
    if (!strcmp(c, "wifi")) openApp(A_WIFI); else if (!strcmp(c, "web")) openApp(A_WEB); else if (!strcmp(c, "files")) openApp(A_FILES); else if (!strcmp(c, "store")) openApp(A_STORE);
    else if (!strcmp(c, "sys")) openApp(A_SYS); else if (!strcmp(c, "ai")) openApp(A_AI); else if (!strcmp(c, "mail")) openApp(A_MAIL); else if (!strcmp(c, "video")) openApp(A_VIDEO); return; }
  if (!strncmp(b, "web ", 4)) { openApp(A_WEB); nav(b + 4, true); return; }
  if (!strncmp(b, "open ", 5)) { openFile(b + 5); return; }
  if (!strcmp(b, "close")) { closeApp(A_BAPP); return; }
  if (!strncmp(b, "write ", 6)) { char *eq = strstr(b, " ="); if (!eq) return; *eq = 0; const char *t = eq + 2; if (*t == ' ') t++; char tmp[100]; expandTpl(t, (int)strlen(t), tmp, sizeof tmp); hw_write(b + 6, tmp, (int)strlen(tmp)); return; }
  if (!strncmp(b, "read $", 6) && isalpha((unsigned char)b[6])) { int v = tolower(b[6]) - 'a'; const char *path = b + 7; while (*path == ' ') path++; char tmp[100]; int r = hw_read(path, tmp, sizeof tmp); if (r < 0) tmp[0] = 0; for (char *q = tmp; *q; q++) if (*q == '\n' || *q == '\r') *q = ' '; cpy(BSTR[v], tmp, 100); return; }
  if (isalpha((unsigned char)b[0]) && !isalpha((unsigned char)b[1])) {
    char *p = b + 1; while (*p == ' ') p++; char op = 0;
    if (strchr("+-*/", *p) && p[1] == '=') { op = *p; p += 2; } else if (*p == '=') p++; else goto call;
    { int i = tolower(b[0]) - 'a'; sp = p; double v = exprCmp();
      if (op == '+') BVAR[i] += v; else if (op == '-') BVAR[i] -= v; else if (op == '*') BVAR[i] *= v; else if (op == '/') BVAR[i] = v != 0 ? BVAR[i] / v : 0; else BVAR[i] = v; return; }
  }
call:
  { char nm[24]; int k = 0; while (b[k] && (isalnum((unsigned char)b[k]) || b[k] == '_') && k < 23) { nm[k] = b[k]; k++; } nm[k] = 0;
    const char *body; int bl; if (bDepth < 6 && findFn(nm, &body, &bl)) { bDepth++; runScript(body, bl); bDepth--; } }
}
static void runScript(const char *s, int n) { int st = 0; for (int i = 0; i <= n; i++) if (i == n || s[i] == ';') { execStmt(s + st, i - st); st = i + 1; } }
static void drawBig(int x, int y, const char *s, int c) {
  for (; *s; s++, x += 18) { unsigned char ch = *s; if (ch < 32 || ch > 126) ch = '?'; const uint8_t *g = FONT + (ch - 32) * 5;
    for (int i = 0; i < 5; i++) for (int j = 0; j < 7; j++) if (g[i] & (1 << j)) fillRect(x + i * 3, y + j * 3, 3, 3, c); }
}
static const char *getArg(const char *p, const char *end, double *out) {
  while (p < end && *p == ' ') p++; if (p >= end) return NULL;
  char t[80]; int l = 0;
  if (*p == '(') { int d = 0; while (p < end) { char c = *p; if (l < 79) t[l++] = c; p++; if (c == '(') d++; else if (c == ')' && --d == 0) break; } }
  else while (p < end && *p != ' ' && l < 79) t[l++] = *p++;
  t[l] = 0; sp = t; *out = exprCmp(); return p;
}
static void drawBapp(int x, int y, int w, int h) {
  fillRect(x, y, w, h, 1); bFieldVar = -1;
  for (const char *p = bappBuf; p && *p;) {
    const char *e = strchr(p, '\n'); const char *end = e ? e : p + strlen(p); const char *q = p; int off = (int)(p - bappBuf); p = e ? e + 1 : NULL;
    while (q < end && *q == ' ') q++;
    if (end - q > 3 && !strncmp(q, "if ", 3)) {
      const char *c = (const char *)memchr(q, ':', end - q); if (!c) continue;
      char t[80]; int l = imin((int)(c - q - 3), 79); memcpy(t, q + 3, l); t[l] = 0; sp = t; if (exprCmp() == 0) continue;
      q = c + 1; while (q < end && *q == ' ') q++;
    }
    double a, b, c, d, f; const char *r;
    if (!strncmp(q, "text ", 5) || !strncmp(q, "big ", 4)) {
      bool big = q[0] == 'b'; r = q + (big ? 4 : 5);
      if ((r = getArg(r, end, &a)) && (r = getArg(r, end, &b)) && (r = getArg(r, end, &c))) {
        if (r < end && *r == ' ') r++; char t[120]; expandTpl(r, (int)(end - r), t, sizeof t);
        if (big) drawBig(x + (int)a, y + (int)b, t, (int)c & 15); else drawText(x + (int)a, y + (int)b, t, (int)c & 15, w - (int)a);
      }
    } else if (!strncmp(q, "rect ", 5)) {
      r = q + 5; if ((r = getArg(r, end, &a)) && (r = getArg(r, end, &b)) && (r = getArg(r, end, &c)) && (r = getArg(r, end, &d)) && (r = getArg(r, end, &f))) fillRect(x + (int)a, y + (int)b, (int)c, (int)d, (int)f & 15);
    } else if (!strncmp(q, "circle ", 7)) {
      r = q + 7; if ((r = getArg(r, end, &a)) && (r = getArg(r, end, &b)) && (r = getArg(r, end, &c)) && (r = getArg(r, end, &d))) circ(x + (int)a, y + (int)b, (int)c, (int)d & 15, true);
    } else if (!strncmp(q, "line ", 5)) {
      r = q + 5; double g;
      if ((r = getArg(r, end, &a)) && (r = getArg(r, end, &b)) && (r = getArg(r, end, &c)) && (r = getArg(r, end, &d)) && (r = getArg(r, end, &g))) {
        int x0 = (int)a, y0 = (int)b, x1 = (int)c, y1 = (int)d, dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, er = dx + dy;
        for (int k = 0; k < 800; k++) { pset(x + x0, y + y0, (int)g & 15); if (x0 == x1 && y0 == y1) break; int e2 = 2 * er; if (e2 >= dy) { er += dy; x0 += sx; } if (e2 <= dx) { er += dx; y0 += sy; } }
      }
    } else if (!strncmp(q, "btn ", 4)) {
      r = q + 4;
      if ((r = getArg(r, end, &a)) && (r = getArg(r, end, &b)) && (r = getArg(r, end, &c)) && (r = getArg(r, end, &d))) {
        if (r < end && *r == ' ') r++; const char *bar = (const char *)memchr(r, '|', end - r); int ll = (int)((bar ? bar : end) - r);
        char t[60]; expandTpl(r, ll, t, sizeof t); int tl = strlen(t); while (tl > 0 && t[tl - 1] == ' ') t[--tl] = 0;
        drawBtn(x + (int)a, y + (int)b, (int)c, (int)d, t, ACT_BAPP, off);
      }
    } else if (!strncmp(q, "field ", 6)) {
      r = q + 6;
      if ((r = getArg(r, end, &a)) && (r = getArg(r, end, &b)) && (r = getArg(r, end, &c))) {
        while (r < end && *r == ' ') r++;
        if (r < end && *r == '$' && isalpha((unsigned char)r[1])) { int v = tolower(r[1]) - 'a'; bFieldVar = v; if (strcmp(FL[F_BAPP].b, BSTR[v])) { cpy(FL[F_BAPP].b, BSTR[v], sizeof FL[F_BAPP].b); FL[F_BAPP].n = (int)strlen(FL[F_BAPP].b); } drawField(x + (int)a, y + (int)b, (int)c, F_BAPP); }
      }
    }
  }
}
static void bappClick(int off) {
  const char *p = bappBuf + off, *e = strchr(p, '\n'); int n = e ? (int)(e - p) : (int)strlen(p);
  const char *bar = (const char *)memchr(p, '|', n); if (!bar) return; runScript(bar + 1, (int)(p + n - bar - 1));
}
static void bappStart() { memset(BVAR, 0, sizeof BVAR); memset(BSTR, 0, sizeof BSTR); bDepth = 0; FL[F_BAPP].n = 0; FL[F_BAPP].b[0] = 0; runDirective("init"); }

// ---------------- App Store ----------------
struct Cat { char name[28], url[160], desc[48]; };
static Cat CAT[16]; static int ncat = 0;
static bool sApps = true; static char catBuf[4100];
static void initCat() {
  static const char *N[7][3] = {{"Calculator", "builtin:calculator", "Real working calculator (scripted)"}, {"Counter", "builtin:counter", "Big number with + / - buttons"}, {"Dice", "builtin:dice", "Roll a six-sided die"},
    {"Notes", "builtin:notes", "Type a note, saved on the SD card"}, {"Quick Links", "builtin:links", "Buttons for handy websites"}, {"Shortcuts", "builtin:shortcuts", "One-click launcher for apps"}, {"About BeniOS", "builtin:about", "Info window (example app)"}};
  for (int i = 0; i < 7; i++) { cpy(CAT[i].name, N[i][0], 28); cpy(CAT[i].url, N[i][1], 160); cpy(CAT[i].desc, N[i][2], 48); } ncat = 7;
}
static const char BI_LINKS[] = "title Quick Links\nsize 220 112\ntext 10 8 10 Open a site in the Browser\nbtn 10 26 200 16 Wikipedia|web https://en.wikipedia.org\nbtn 10 46 200 16 NPR text news|web https://text.npr.org\nbtn 10 66 200 16 DuckDuckGo|web https://html.duckduckgo.com/html/\nbtn 10 86 200 16 Close|close\n";
static const char BI_SHORT[] = "title Shortcuts\nsize 220 124\nbtn 10 8 96 16 Wi-Fi|app wifi\nbtn 114 8 96 16 Browser|app web\nbtn 10 30 96 16 Files|app files\nbtn 114 30 96 16 App Store|app store\nbtn 10 52 96 16 AI|app ai\nbtn 114 52 96 16 B-mail|app mail\nbtn 10 74 96 16 Video|app video\nbtn 114 74 96 16 System|app sys\nbtn 10 98 200 16 Close|close\n";
static const char BI_ABOUT[] = "title About BeniOS\nsize 220 92\nrect 6 6 208 18 4\ntext 12 11 10 BeniOS Lite\ntext 10 32 9 Every pixel is drawn by the ESP32-S3.\ntext 10 44 11 Apps are small .bapp text files.\nbtn 10 64 100 16 System info|app sys\nbtn 114 64 96 16 Close|close\n";
static const char BI_CALC[] = R"BAPP(title Calculator
size 168 190
init a=0; b=0; o=0; f=0; p=0
fn digit = if f: a=0; if f: p=0; if f: f=0; if p==0: a=a*10+d; if p: a=a+d*p; if p: p=p/10
fn apply = if o==1: a=b+a; if o==2: a=b-a; if o==3: a=b*a; if o==4: a=b/(a+(a==0))
fn op = if f==0: apply; b=a; o=k; f=1; p=0
rect 6 6 156 26 0
big 10 11 10 {a}
btn 6 38 36 26 7|d=7; digit
btn 46 38 36 26 8|d=8; digit
btn 86 38 36 26 9|d=9; digit
btn 126 38 36 26 /|k=4; op
btn 6 68 36 26 4|d=4; digit
btn 46 68 36 26 5|d=5; digit
btn 86 68 36 26 6|d=6; digit
btn 126 68 36 26 *|k=3; op
btn 6 98 36 26 1|d=1; digit
btn 46 98 36 26 2|d=2; digit
btn 86 98 36 26 3|d=3; digit
btn 126 98 36 26 -|k=2; op
btn 6 128 36 26 C|a=0; b=0; o=0; f=0; p=0
btn 46 128 36 26 0|d=0; digit
btn 86 128 36 26 .|if f: a=0; if f: f=0; if p==0: p=0.1
btn 126 128 36 26 +|k=1; op
btn 6 158 156 26 =|if f==0: apply; o=0; f=1; b=a
)BAPP";
static const char BI_COUNTER[] = R"BAPP(title Counter
size 160 96
init n=0
text 10 8 11 Tap the buttons
big 52 24 10 {n}
btn 10 66 40 20 -|n-=1
btn 60 66 40 20 +|n+=1
btn 110 66 40 20 Reset|n=0
)BAPP";
static const char BI_DICE[] = R"BAPP(title Dice
size 160 100
init n=1
text 10 8 11 Roll a six-sided die
big 62 26 14 {n}
btn 10 68 140 20 Roll|n=int(rnd*6)+1
)BAPP";
static const char BI_NOTES[] = R"BAPP(title Notes
size 240 100
init read $n /apps/note.txt
text 8 8 11 Type a note, press Save
field 8 24 224 $n
btn 8 48 60 16 Save|write /apps/note.txt = {$n}; $m = Saved!
btn 72 48 60 16 Clear|$n = ; $m =
text 8 74 15 {$m}
)BAPP";
static bool installBuiltin(const char *id, const char *name) {
  const char *d = !strcmp(id, "links") ? BI_LINKS : !strcmp(id, "shortcuts") ? BI_SHORT : !strcmp(id, "about") ? BI_ABOUT : !strcmp(id, "calculator") ? BI_CALC : !strcmp(id, "counter") ? BI_COUNTER : !strcmp(id, "dice") ? BI_DICE : !strcmp(id, "notes") ? BI_NOTES : NULL; if (!d) return false;
  if (!hw_sd_ok()) { snprintf(smsg, sizeof smsg, "No SD card inserted"); return true; }
  char p[60]; snprintf(p, sizeof p, "/apps/%s.bapp", id);
  if (hw_write(p, d, strlen(d))) snprintf(smsg, sizeof smsg, "Saved %s - open it in Files > apps", p); else snprintf(smsg, sizeof smsg, "Failed: cannot write SD");
  return true;
}
static void doDownload(const char *url, const char *name) {
  if (!strncmp(url, "builtin:", 8) && installBuiltin(url + 8, name)) return;
  char nm[60]; int w = 0; for (const char *s = name; *s && w < 50; s++) if (isalnum((unsigned char)*s) || *s == '.' || *s == '_' || *s == '-') nm[w++] = *s; nm[w] = 0;
  if (!w) { const char *q = strrchr(url, '/'); char t[60]; cpy(t, q ? q + 1 : "file", sizeof t); char *qm = strchr(t, '?'); if (qm) *qm = 0; for (char *s = t; *s && w < 50; s++) if (isalnum((unsigned char)*s) || *s == '.' || *s == '_' || *s == '-') nm[w++] = *s; nm[w] = 0; if (!w) strcpy(nm, "file"); }
  if (sApps && !strchr(nm, '.')) strcat(nm, ".bapp");
  snprintf(jobPath, sizeof jobPath, "%s/%s", sApps ? "/apps" : "/downloads", nm); cpy(jobUrl, url, sizeof jobUrl); job = J_DL;
  snprintf(smsg, sizeof smsg, "Downloading..."); dirty = true;
}
static void drawStore(int x, int y, int w, int h) {
  drawText(x + 4, y + 6, "URL", 8); drawField(x + 34, y + 4, w - 40, F_SURL);
  drawText(x + 4, y + 22, "Name", 8); drawField(x + 34, y + 20, 110, F_SNAME);
  drawBtn(x + 150, y + 20, 66, 12, sApps ? "to /apps" : "to /downl", ACT_SDEST, 0, 12); drawBtn(x + 220, y + 20, 70, 12, "Download", ACT_SGET, 0);
  drawText(x + 4, y + 36, smsg, strstr(smsg, "Saved") ? 15 : strstr(smsg, "Fail") || strstr(smsg, "No ") ? 13 : 14, w - 8);
  fillRect(x + 4, y + 48, w - 8, 1, 4);
  drawText(x + 4, y + 56, "Catalog", 8); drawField(x + 48, y + 54, w - 100, F_CAT); drawBtn(x + w - 48, y + 54, 44, 12, "Load", ACT_SCAT, 0);
  int top = y + 70, rows = (y + h - top) / 22; SCRL[A_STORE] = clampScroll(SCRL[A_STORE], ncat, rows);
  if (!ncat) { drawText(x + 6, top + 4, "Catalog = text file, one app per line:", 11); drawText(x + 6, top + 14, "name|https://url/app.bapp|description", 11); }
  for (int r = 0; r < rows; r++) {
    int i = SCRL[A_STORE] + r; if (i >= ncat) break; int ry = top + r * 22;
    fillRect(x + 4, ry, w - 8, 20, 0); drawText(x + 8, ry + 3, CAT[i].name, 10, w - 80); drawText(x + 8, ry + 12, CAT[i].desc, 11, w - 80);
    drawBtn(x + w - 56, ry + 4, 46, 12, "Get", ACT_SCATGET, i);
  }
}
static void parseCatalog(char *b) {
  ncat = 0; sanitize(b, strlen(b));
  for (char *p = b; p && *p && ncat < 16;) {
    char *e = strchr(p, '\n'); if (e) *e = 0; char *u = strchr(p, '|');
    if (u) { *u++ = 0; char *d = strchr(u, '|'); if (d) *d++ = 0; cpy(CAT[ncat].name, p, 28); cpy(CAT[ncat].url, u, 160); cpy(CAT[ncat].desc, d ? d : "", 48); ncat++; }
    p = e ? e + 1 : NULL;
  }
}

// ---------------- wallpaper (24/32-bit BMP from the SD card -> 16-colour dithered) ----------------
static uint8_t *WALL = NULL; static bool wallOn = false, wallTried = false; static char wallPath[100] = "", wallMsg[70] = "";
static char BGL[24][64]; static int nbg = 0; static bool sysBg = false;
static bool loadWall(const char *path) {
  uint8_t hd[64];
  if (hw_read_at(path, 0, (char *)hd, 54) < 54 || hd[0] != 'B' || hd[1] != 'M') { snprintf(wallMsg, sizeof wallMsg, "Not a BMP file"); return false; }
  auto u32 = [&](int o) { return (uint32_t)hd[o] | ((uint32_t)hd[o + 1] << 8) | ((uint32_t)hd[o + 2] << 16) | ((uint32_t)hd[o + 3] << 24); };
  uint32_t off = u32(10), dib = u32(14), comp = u32(30), ncol = u32(46); int w = (int)u32(18), h = (int)u32(22), bpp = hd[28] | (hd[29] << 8);
  bool top = h < 0; if (top) h = -h;
  if (!(bpp == 1 || bpp == 4 || bpp == 8 || bpp == 16 || bpp == 24 || bpp == 32) || (comp != 0 && comp != 3) || w <= 0 || h <= 0 || w > 1000000 || h > 1000000) { snprintf(wallMsg, sizeof wallMsg, "Unsupported BMP (compressed?)"); return false; }
  uint8_t pl[256][3]; memset(pl, 0, sizeof pl);
  if (bpp <= 8) {
    int nc = ncol ? (int)ncol : (1 << bpp); if (nc > 256) nc = 256; uint8_t pb[1024];
    if (hw_read_at(path, 14 + dib, (char *)pb, nc * 4) < nc * 4) { snprintf(wallMsg, sizeof wallMsg, "Bad palette"); return false; }
    for (int i = 0; i < nc; i++) { pl[i][0] = pb[i * 4 + 2]; pl[i][1] = pb[i * 4 + 1]; pl[i][2] = pb[i * 4]; }
  }
  uint64_t bpr = (((uint64_t)w * bpp + 31) / 32) * 4;
  if (bpr > 3000000ull) { snprintf(wallMsg, sizeof wallMsg, "Picture too wide"); return false; }
  if ((uint64_t)off + bpr * (uint64_t)h > 0xFFFFFFFFull) { snprintf(wallMsg, sizeof wallMsg, "File too large (4 GB max)"); return false; }
  if (!WALL) WALL = (uint8_t *)hw_alloc(sizeof FB);
  if (!WALL) { snprintf(wallMsg, sizeof wallMsg, "Not enough memory"); return false; }
  uint8_t *rowb = (uint8_t *)hw_alloc((unsigned)bpr);
  if (!rowb) { snprintf(wallMsg, sizeof wallMsg, "Not enough RAM for a %d px wide row", w); return false; }
  int cw, ch;
  if ((long long)w * FBH > (long long)h * FBW) { ch = h; cw = (int)((long long)h * FBW / FBH); } else { cw = w; ch = (int)((long long)w * FBH / FBW); }
  if (cw < 1) cw = 1; if (ch < 1) ch = 1;
  int ox = (w - cw) / 2, oy = (h - ch) / 2;
  static const uint8_t BAY[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
  int pr[16], pg[16], pb2[16]; for (int i = 0; i < 16; i++) { pr[i] = PAL[i] >> 16; pg[i] = (PAL[i] >> 8) & 255; pb2[i] = PAL[i] & 255; }
  for (int y = 0; y < FBH; y++) {
    int sy = oy + (int)((long long)y * ch / FBH), fr = top ? sy : h - 1 - sy;
    if (hw_read_at(path, off + (uint32_t)((uint64_t)fr * bpr), (char *)rowb, (int)bpr) < (int)bpr) { hw_free(rowb); snprintf(wallMsg, sizeof wallMsg, "Read error"); return false; }
    for (int x = 0; x < FBW; x++) {
      int sx = ox + (int)((long long)x * cw / FBW), r, g, b;
      if (bpp >= 24) { const uint8_t *p = rowb + sx * (bpp / 8); b = p[0]; g = p[1]; r = p[2]; }
      else if (bpp == 16) { uint16_t v = rowb[sx * 2] | (rowb[sx * 2 + 1] << 8); if (comp == 3) { r = ((v >> 11) & 31) * 255 / 31; g = ((v >> 5) & 63) * 255 / 63; b = (v & 31) * 255 / 31; } else { r = ((v >> 10) & 31) * 255 / 31; g = ((v >> 5) & 31) * 255 / 31; b = (v & 31) * 255 / 31; } }
      else { int idx = bpp == 8 ? rowb[sx] : bpp == 4 ? ((sx & 1) ? (rowb[sx >> 1] & 15) : (rowb[sx >> 1] >> 4)) : ((rowb[sx >> 3] >> (7 - (sx & 7))) & 1); r = pl[idx][0]; g = pl[idx][1]; b = pl[idx][2]; }
      int t = (BAY[(y & 3) * 4 + (x & 3)] * 2 - 15) * 3 / 2;
      r = imax(0, imin(255, r + t)); g = imax(0, imin(255, g + t)); b = imax(0, imin(255, b + t)); int best = 0, bd = 1 << 30;
      for (int i = 0; i < 16; i++) { int dr = r - pr[i], dg = g - pg[i], db = b - pb2[i], d = dr * dr * 2 + dg * dg * 3 + db * db; if (d < bd) { bd = d; best = i; } }
      uint8_t &q = WALL[y * (FBW / 2) + (x >> 1)]; q = (x & 1) ? (uint8_t)((q & 0xF0) | best) : (uint8_t)((q & 0x0F) | (best << 4));
    }
  }
  hw_free(rowb); wallOn = true; snprintf(wallMsg, sizeof wallMsg, "Background set"); return true;
}
static void setWall(const char *path) { wallTried = true; if (loadWall(path)) { cpy(wallPath, path, sizeof wallPath); hw_pref_set("wall", wallPath); } }
void ui_wall_request(const char *path) { cpy(jobPath, path, sizeof jobPath); job = J_WALL; snprintf(wallMsg, sizeof wallMsg, "Loading picture..."); dirty = true; }
static void scanPics() {
  static FEnt t[40]; nbg = 0; const char *dirs[2] = {"/wallpapers", "/"};
  for (int d = 0; d < 2; d++) {
    int n = hw_ls(dirs[d], t, 40);
    for (int i = 0; i < n && nbg < 24; i++) { const char *e = strrchr(t[i].name, '.'); if (t[i].dir || !e || strcasecmp(e, ".bmp")) continue; snprintf(BGL[nbg++], 64, "%s%s%s", dirs[d], d ? "" : "/", t[i].name); }
  }
}

// ---------------- System ----------------
static void drawSys(int x, int y, int w, int h) {
  if (sysBg) {
    drawText(x + 6, y + 5, "Pick a picture (24-bit BMP)", 10); drawBtn(x + w - 52, y + 3, 46, 12, "Back", ACT_BGBACK, 0, 12);
    int rows = (h - 40) / 11; if (!nbg) { drawText(x + 6, y + 24, "No .bmp files found.", 14); drawText(x + 6, y + 36, "Use the viewer page's 'Picture' button,", 11, w - 12); drawText(x + 6, y + 46, "or copy a 24-bit BMP to /wallpapers.", 11, w - 12); }
    for (int i = 0; i < nbg && i < rows; i++) { int ry = y + 20 + i * 11; if (over(x + 4, ry, w - 8, 11)) fillRect(x + 4, ry, w - 8, 11, 3); drawText(x + 8, ry + 2, BGL[i] + 1, 9, w - 20); addHit(x + 4, ry, w - 8, 11, ACT_BGSET, i); }
    if (wallMsg[0]) drawText(x + 6, y + h - 10, wallMsg, 14, w - 12); return;
  }
  char s[80], ss[36], ip[24]; int rs = 0, ly = y + 6; hw_sta_info(ss, sizeof ss, ip, sizeof ip, &rs);
  drawText(x + 6, ly, "BeniOS Lite", 10); ly += 12;
  drawText(x + 6, ly, "Hotspot : BeniPC (open)", 9); ly += 10;
  snprintf(s, sizeof s, "Clients : %d", hw_clients()); drawText(x + 6, ly, s, 9); ly += 10;
  if (hw_conn_state() == 2) snprintf(s, sizeof s, "Online  : %.14s %d dBm", ss, rs); else snprintf(s, sizeof s, "Online  : no");
  drawText(x + 6, ly, s, 9, w - 12); ly += 10;
  if (hw_sd_ok()) { unsigned u, t; hw_sd_info(&u, &t); snprintf(s, sizeof s, "SD card : %u / %u MB", u, t); } else snprintf(s, sizeof s, "SD card : not inserted");
  drawText(x + 6, ly, s, 9); ly += 10;
  snprintf(s, sizeof s, "Free RAM: %u KB", hw_heap()); drawText(x + 6, ly, s, 9); ly += 10;
  unsigned up = hw_uptime(); snprintf(s, sizeof s, "Uptime  : %um %us", up / 60, up % 60); drawText(x + 6, ly, s, 9); ly += 10;
  drawText(x + 6, ly, "Screen  : 480x272, 16 colors", 11);
  drawBtn(x + 6, y + h - 40, 100, 12, "Background...", ACT_BGPICK, 0); drawBtn(x + 110, y + h - 40, 70, 12, "Default", ACT_BGDEF, 0, 12);
  if (wallMsg[0]) drawText(x + 6, y + h - 22, wallMsg, 15, w - 12);
}

// ---------------- text helpers (AI + mail) ----------------
static const char *LATC = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
static char cpMap(int cp) {
  if (cp >= 0xC0 && cp <= 0xFF) return LATC[cp - 0xC0];
  if (cp == 0x151) return 'o'; if (cp == 0x171) return 'u'; if (cp == 0x150) return 'O'; if (cp == 0x170) return 'U';
  if (cp == 0x2019 || cp == 0x2018) return '\''; if (cp == 0x201C || cp == 0x201D) return '"'; if (cp == 0x2013 || cp == 0x2014) return '-';
  if (cp == 0x2022) return '*'; if (cp == 0xA0) return ' '; if (cp == 0x2026) return '.'; return '?';
}
static int asciiFold(char *b, int n) {
  int w = 0;
  for (int r = 0; r < n;) {
    unsigned char c = b[r]; if (c < 0x80) { b[w++] = c; r++; continue; }
    int cp = 0, ln = 1;
    if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; ln = 2; } else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; ln = 3; } else if ((c & 0xF8) == 0xF0) { cp = c & 7; ln = 4; }
    for (int i = 1; i < ln && r + i < n; i++) cp = (cp << 6) | (b[r + i] & 0x3F);
    r += ln; b[w++] = cpMap(cp);
  }
  b[w] = 0; return w;
}
static int b64v(char c) { if (c >= 'A' && c <= 'Z') return c - 'A'; if (c >= 'a' && c <= 'z') return c - 'a' + 26; if (c >= '0' && c <= '9') return c - '0' + 52; if (c == '+') return 62; if (c == '/') return 63; return -1; }
static int b64dec(const char *in, int n, char *out, int on) {
  int w = 0, acc = 0, bits = 0;
  for (int i = 0; i < n && w < on - 1; i++) { int v = b64v(in[i]); if (v < 0) continue; acc = ((acc << 6) | v) & 0xFFFFFF; bits += 6; if (bits >= 8) { bits -= 8; out[w++] = (acc >> bits) & 0xFF; } }
  out[w] = 0; return w;
}
static int hex2(char a, char b) { return ((isdigit(a) ? a - '0' : tolower(a) - 'a' + 10) << 4) | (isdigit(b) ? b - '0' : tolower(b) - 'a' + 10); }
static int qpdec(const char *in, int n, char *out, int on) {
  int w = 0;
  for (int i = 0; i < n && w < on - 1; i++) {
    if (in[i] == '=' && i + 2 < n && isxdigit(in[i + 1]) && isxdigit(in[i + 2])) { out[w++] = hex2(in[i + 1], in[i + 2]); i += 2; }
    else if (in[i] == '=' && i + 1 < n && (in[i + 1] == '\n' || in[i + 1] == '\r')) { i++; if (in[i] == '\r' && i + 1 < n && in[i + 1] == '\n') i++; }
    else out[w++] = in[i];
  }
  out[w] = 0; return w;
}
static void mimeWords(char *s) {  // decode =?utf-8?B?...?= in place
  char *r = s, *w = s;
  while (*r) {
    if (r[0] == '=' && r[1] == '?') {
      char *q1 = strchr(r + 2, '?');
      if (q1 && q1[2] == '?' && strchr("BbQq", q1[1])) {
        char *d = q1 + 3, *e = strstr(d, "?=");
        if (e) {
          char tmp[200]; int tn = 0;
          if (q1[1] == 'B' || q1[1] == 'b') tn = b64dec(d, imin((int)(e - d), 260), tmp, 199);
          else for (char *p = d; p < e && tn < 199; p++) { if (*p == '_') tmp[tn++] = ' '; else if (*p == '=' && p + 2 < e + 1 && isxdigit(p[1]) && isxdigit(p[2])) { tmp[tn++] = hex2(p[1], p[2]); p += 2; } else tmp[tn++] = *p; }
          tmp[tn] = 0; tn = asciiFold(tmp, tn); if (w + tn <= e + 2) { memcpy(w, tmp, tn); w += tn; r = e + 2; if (r[0] == ' ' && r[1] == '=' && r[2] == '?') r++; continue; }
        }
      }
    }
    *w++ = *r++;
  }
  *w = 0;
}
static bool hdrGet(const char *h, int hn, const char *name, char *val, int vn) {
  int nl = strlen(name), i = 0;
  while (i < hn) {
    int ls = i; while (i < hn && h[i] != '\n') i++; int le = i; i++;
    if (le - ls > nl && h[ls + nl] == ':' && !strncasecmp(h + ls, name, nl)) {
      int w = 0, p = ls + nl + 1;
      for (;;) {
        while (p < le && (h[p] == ' ' || h[p] == '\t')) p++;
        while (p < le && h[p] != '\r' && w < vn - 1) val[w++] = h[p++];
        if (i < hn && (h[i] == ' ' || h[i] == '\t')) { if (w < vn - 1) val[w++] = ' '; p = i; while (i < hn && h[i] != '\n') i++; le = i; i++; } else break;
      }
      val[w] = 0; return true;
    }
  }
  return false;
}
static const char *findStr(const char *h, int hn, const char *nd) {
  int l = strlen(nd); for (int i = 0; i + l <= hn; i++) if (!memcmp(h + i, nd, l)) return h + i; return NULL;
}
// Extracts readable text from a raw e-mail (handles multipart, base64, quoted-printable, html). want: 0 plain, 1 html
static int mimeText(const char *m, int n, char *out, int on, int depth, int want) {
  int i = 0, hn = n, bs = n;
  while (i < n) { int ls = i; while (i < n && m[i] != '\n') i++; int len = i - ls; if (len == 0 || (len == 1 && m[ls] == '\r')) { hn = ls; bs = i < n ? i + 1 : n; break; } i++; }
  char ct[200] = "", cte[40] = ""; hdrGet(m, hn, "content-type", ct, sizeof ct); hdrGet(m, hn, "content-transfer-encoding", cte, sizeof cte);
  const char *body = m + bs; int bn = n - bs;
  if (strcasestr(ct, "multipart/") && depth < 3) {
    char bnd[100] = ""; const char *bp = strcasestr(ct, "boundary=");
    if (bp) { bp += 9; char q = (*bp == '"') ? (bp++, '"') : ';'; int k = 0; while (*bp && *bp != q && *bp != ' ' && k < 90) bnd[k++] = *bp++; bnd[k] = 0; }
    if (!bnd[0]) return 0;
    char mk[110]; snprintf(mk, sizeof mk, "--%s", bnd);
    const char *p = findStr(body, bn, mk);
    while (p) {
      const char *ps = p + strlen(mk); if (ps + 1 < body + bn && ps[0] == '-' && ps[1] == '-') break;
      while (ps < body + bn && *ps != '\n') ps++; if (ps < body + bn) ps++;
      char mk2[112]; snprintf(mk2, sizeof mk2, "\n%s", mk);
      const char *nx = findStr(ps, (int)(body + bn - ps), mk2); int pl = nx ? (int)(nx - ps) : (int)(body + bn - ps);
      int r = mimeText(ps, pl, out, on, depth + 1, want); if (r > 0) return r;
      if (!nx) break; p = nx + 1;
    }
    return 0;
  }
  bool html = strcasestr(ct, "text/html") != NULL; bool text = !ct[0] || strcasestr(ct, "text/plain") || html;
  if (!text || (want == 0 && html) || (want == 1 && !html)) return 0;
  int len;
  if (strcasestr(cte, "base64")) len = b64dec(body, bn, out, on); else if (strcasestr(cte, "quoted")) len = qpdec(body, bn, out, on);
  else { len = imin(bn, on - 1); memcpy(out, body, len); out[len] = 0; }
  len = asciiFold(out, len);
  if (html) { int sl = linkN, su = linkUsed; char st[48]; memcpy(st, pageTitle, 48); noLinks = true; len = convertHtml(out, len, ""); noLinks = false; linkN = sl; linkUsed = su; memcpy(pageTitle, st, 48); }
  return len;
}
static void shortFrom(char *s) {
  mimeWords(s); char *lt = strchr(s, '<');
  if (lt && lt > s) { *lt = 0; char *a = s; while (*a == ' ' || *a == '"') a++; int l = strlen(a); while (l > 0 && (a[l - 1] == ' ' || a[l - 1] == '"')) a[--l] = 0; memmove(s, a, l + 1); }
  else if (lt) { char *g = strchr(lt, '>'); if (g) *g = 0; memmove(s, lt + 1, strlen(lt + 1) + 1); }
}
static void jsonEsc(const char *s, char *o, int on) {
  int w = 0; for (; *s && w < on - 7; s++) { unsigned char c = *s; if (c == '"' || c == '\\') { o[w++] = '\\'; o[w++] = c; } else if (c == '\n') { o[w++] = '\\'; o[w++] = 'n'; } else if (c < 32) o[w++] = ' '; else o[w++] = c; }
  o[w] = 0;
}
static int jsonGet(const char *j, const char *key, char *o, int on) {  // key like "\"text\"" ; tolerates spaces/pretty-printed JSON
  const char *p = strstr(j, key); if (!p) return -1; p += strlen(key);
  while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++; if (*p != ':') return -1; p++;
  while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++; if (*p != '"') return -1; p++;
  int w = 0;
  while (*p && *p != '"' && w < on - 1) {
    if (*p == '\\') { p++; char c = *p++; if (c == 'n') o[w++] = '\n'; else if (c == 't' || c == 'r') o[w++] = ' ';
      else if (c == 'u') { unsigned v = 0; for (int i = 0; i < 4 && isxdigit(*p); i++, p++) v = v * 16 + (isdigit(*p) ? *p - '0' : tolower(*p) - 'a' + 10); o[w++] = v < 128 ? (char)v : cpMap(v); }
      else o[w++] = c; }
    else o[w++] = *p++;
  }
  o[w] = 0; return w;
}

// ---------------- AI assistant ----------------
static char aiKey[140] = "", aiModel[48] = "gemini-2.5-flash"; static bool aiCfg = false, aiBusy = false;
static char aiLog[5200]; static int aiLen = 0; static char aiHist[6][360]; static int aiHn = 0;
static char aiReq[3600], aiResp[6500];  // aiResp is also used as scratch for e-mail
static void aiAppend(const char *s) {
  int l = strlen(s);
  if (aiLen + l > (int)sizeof aiLog - 2) { int cut = aiLen / 2; char *nl = strchr(aiLog + cut, '\n'); if (nl) cut = nl - aiLog + 1; memmove(aiLog, aiLog + cut, aiLen - cut + 1); aiLen -= cut; }
  memcpy(aiLog + aiLen, s, l); aiLen += l; aiLog[aiLen] = 0; SCRL[A_AI] = 99999;
}
static void aiPush(const char *s) {
  if (aiHn == 6) { memmove(aiHist[0], aiHist[2], 4 * 360); aiHn = 4; }
  cpy(aiHist[aiHn++], s, 360);
}
static void drawAI(int x, int y, int w, int h) {
  if (!aiKey[0] || aiCfg) {
    drawText(x + 6, y + 6, "AI assistant (Google Gemini)", 10); drawText(x + 6, y + 20, "Get a free key: aistudio.google.com/apikey", 11, w - 12);
    drawText(x + 6, y + 38, "Key", 8); drawField(x + 38, y + 36, w - 44, F_AIKEY, true);
    drawText(x + 6, y + 54, "Model", 8); drawField(x + 38, y + 52, w - 44, F_AIMODEL);
    drawBtn(x + 6, y + 72, 70, 12, "Save", ACT_AISAVE, 0);
    drawText(x + 6, y + 94, "The key is saved in the ESP32 flash, not encrypted.", 14, w - 12);
    drawText(x + 6, y + 106, "Free tier has usage limits set by Google.", 11, w - 12); return;
  }
  int ch = h - 20; fillRect(x, y, w, ch, 1);
  if (!aiLen) drawText(x + 6, y + 8, "Ask me anything. Type below and press Enter.", 11, w - 12);
  int total = 0; drawRich(aiLog, aiLen, x, y, w, ch, SCRL[A_AI], &total, false); SCRL[A_AI] = clampScroll(SCRL[A_AI], total, ch / 9);
  int iy = y + h - 16; drawField(x + 4, iy, w - 124, F_AIIN);
  drawBtn(x + w - 116, iy, 44, 12, aiBusy ? "..." : "Send", ACT_AISEND, 0); drawBtn(x + w - 68, iy, 30, 12, "New", ACT_AICLR, 0, 12); drawBtn(x + w - 34, iy, 30, 12, "Key", ACT_AICFG, 0, 12);
}
static void aiSend() {
  if (aiBusy || !FL[F_AIIN].n || !aiKey[0]) return;
  char t[160]; snprintf(t, sizeof t, "You: %s\n", FL[F_AIIN].b); aiAppend(t); aiPush(FL[F_AIIN].b);
  FL[F_AIIN].n = 0; FL[F_AIIN].b[0] = 0; aiBusy = true; job = J_AI;
}

// ---------------- B-mail ----------------
struct MHead { char from[60], subj[80], date[32]; };
int hw_mail_list(const char *host, const char *user, const char *pass, int proto, MHead *o, int max, int *total, char *err, int en);
int hw_mail_raw(const char *host, const char *user, const char *pass, int proto, int idx, char *buf, int max, char *err, int en);
bool hw_mail_send(const char *host, const char *user, const char *pass, const char *from, const char *to, const char *subj, const char *body, char *err, int en);
static int mproto = 0;  // 0 = IMAP (993), 1 = POP3 (995)
static MHead MH[8]; static int mcount = 0, mtotal = 0, mtab = 0, mopen = 0; static char mmsg[100] = "", bodyBuf[500]; static int bodyN = 0;
struct MProv { const char *pat, *imap, *pop, *smtp, *note; };
static void mailAuto() {
  const char *u = FL[F_MUSER].b, *at = strchr(u, '@');
  if (!at || !at[1]) { snprintf(mmsg, sizeof mmsg, "Fail: type your email address first"); return; }
  const char *d = at + 1;
  static const MProv T[] = {
    {"gmail.com", "imap.gmail.com", "pop.gmail.com", "smtp.gmail.com", "Gmail: use an App Password"}, {"googlemail.com", "imap.gmail.com", "pop.gmail.com", "smtp.gmail.com", "Gmail: use an App Password"},
    {"yahoo.", "imap.mail.yahoo.com", "pop.mail.yahoo.com", "smtp.mail.yahoo.com", "Yahoo: use an App Password"}, {"ymail.com", "imap.mail.yahoo.com", "pop.mail.yahoo.com", "smtp.mail.yahoo.com", "Yahoo: use an App Password"},
    {"aol.", "imap.aol.com", "pop.aol.com", "smtp.aol.com", "AOL: use an App Password"}, {"gmx.", "imap.gmx.net", "pop.gmx.net", "mail.gmx.net", "GMX: enable IMAP/POP in settings"},
    {"web.de", "imap.web.de", "pop3.web.de", "smtp.web.de", "WEB.DE: enable IMAP/POP in settings"}, {"mail.com", "imap.mail.com", "pop.mail.com", "smtp.mail.com", ""},
    {"zoho.", "imap.zoho.com", "pop.zoho.com", "smtp.zoho.com", "Zoho: enable IMAP in settings"}, {"yandex.", "imap.yandex.com", "pop.yandex.com", "smtp.yandex.com", "Yandex: enable IMAP + app password"},
    {"fastmail.", "imap.fastmail.com", "pop.fastmail.com", "smtp.fastmail.com", "Fastmail: use an App Password"},
    {"icloud.com", "imap.mail.me.com", "", "smtp.mail.me.com", "iCloud: reading works, sending needs port 587 (unsupported)"}, {"me.com", "imap.mail.me.com", "", "smtp.mail.me.com", "iCloud: sending unsupported"}, {"mac.com", "imap.mail.me.com", "", "smtp.mail.me.com", "iCloud: sending unsupported"},
    {"outlook.", "outlook.office365.com", "outlook.office365.com", "smtp-mail.outlook.com", "Outlook/Hotmail need OAuth: not supported"}, {"hotmail.", "outlook.office365.com", "outlook.office365.com", "smtp-mail.outlook.com", "Outlook/Hotmail need OAuth: not supported"},
    {"live.", "outlook.office365.com", "outlook.office365.com", "smtp-mail.outlook.com", "Outlook/Hotmail need OAuth: not supported"}, {"msn.com", "outlook.office365.com", "outlook.office365.com", "smtp-mail.outlook.com", "Outlook/Hotmail need OAuth: not supported"}};
  for (auto &pv : T) {
    size_t pl = strlen(pv.pat); bool m = pv.pat[pl - 1] == '.' ? !strncasecmp(d, pv.pat, pl) : !strcasecmp(d, pv.pat);
    if (!m) continue;
    fldSet(F_MPOP, (mproto && pv.pop[0]) ? pv.pop : pv.imap); fldSet(F_MSMTP, pv.smtp);
    snprintf(mmsg, sizeof mmsg, "%s", pv.note[0] ? pv.note : "Servers filled in"); return;
  }
  char hs[100]; snprintf(hs, sizeof hs, "%s.%s", mproto ? "pop" : "imap", d); fldSet(F_MPOP, hs); snprintf(hs, sizeof hs, "smtp.%s", d); fldSet(F_MSMTP, hs);
  snprintf(mmsg, sizeof mmsg, "Unknown provider: guessed names, edit if needed");
}
static void drawMail(int x, int y, int w, int h) {
  static const char *T[3] = {"Inbox", "Write", "Setup"};
  for (int i = 0; i < 3; i++) drawBtn(x + 4 + i * 56, y + 3, 52, 12, T[i], ACT_MTAB, i, mtab == i ? 5 : 12);
  if (mtab == 0) {
    drawBtn(x + w - 64, y + 3, 60, 12, "Refresh", ACT_MREF, 0);
    int top = y + 20, rows = (h - 34) / 22;
    if (!mcount) drawText(x + 8, top + 6, "Press Refresh (set up your account first).", 11, w - 16);
    for (int r = 0; r < rows && r < mcount; r++) {
      int ry = top + r * 22; bool hv = over(x + 4, ry, w - 8, 20); fillRect(x + 4, ry, w - 8, 20, hv ? 3 : 0);
      drawText(x + 8, ry + 3, MH[r].from, 8, w - 20); drawText(x + 8, ry + 12, MH[r].subj, 9, w - 20); addHit(x + 4, ry, w - 8, 20, ACT_MOPEN, r);
    }
  } else if (mtab == 1) {
    drawText(x + 4, y + 22, "To", 8); drawField(x + 40, y + 20, w - 46, F_MTO);
    drawText(x + 4, y + 38, "Subj", 8); drawField(x + 40, y + 36, w - 46, F_MSUB);
    int by = y + 54, bh = h - 54 - 32; fillRect(x + 4, by, w - 8, bh, 0); box(x + 4, by, w - 8, bh, focusF == F_MBODY ? 7 : 4); addHit(x + 4, by, w - 8, bh, ACT_FLD, F_MBODY);
    char tmp[510]; memcpy(tmp, bodyBuf, bodyN); tmp[bodyN] = 0; if (focusF == F_MBODY && ((hw_uptime() * 2) & 1) == 0) { tmp[bodyN] = '_'; tmp[bodyN + 1] = 0; }
    int sv = cy1, sy = cy0; cy0 = imax(cy0, by + 1); cy1 = imin(cy1, by + bh - 1); drawRich(tmp, strlen(tmp), x + 5, by + 1, w - 10, bh - 2, 0, NULL, false); cy0 = sy; cy1 = sv;
    drawBtn(x + 4, y + h - 28, 60, 12, "Send", ACT_MSEND, 0);
  } else {
    drawText(x + 4, y + 22, "Email", 8); drawField(x + 44, y + 20, w - 50, F_MUSER);
    drawText(x + 4, y + 38, "Pass", 8); drawField(x + 44, y + 36, w - 50, F_MPASS, true);
    drawText(x + 4, y + 54, mproto ? "POP3" : "IMAP", 8); drawField(x + 44, y + 52, w - 50, F_MPOP);
    drawText(x + 4, y + 70, "SMTP", 8); drawField(x + 44, y + 68, w - 50, F_MSMTP);
    drawBtn(x + 4, y + 86, 56, 12, "Save", ACT_MSAVE, 0); drawBtn(x + 64, y + 86, 56, 12, "Auto", ACT_MAUTO, 0, 12); drawBtn(x + 124, y + 86, 70, 12, mproto ? "Use IMAP" : "Use POP3", ACT_MPROTO, 0, 12);
    drawText(x + 4, y + 104, "Type your email, press Auto, then Save.", 11, w - 8);
    drawText(x + 4, y + 114, "Ports: IMAP 993, POP3 995, SMTP 465 (SSL).", 11, w - 8);
    drawText(x + 4, y + 124, "Gmail/Yahoo/AOL: use an App Password.", 14, w - 8);
    drawText(x + 4, y + 134, "Outlook/Hotmail: not supported (OAuth only).", 13, w - 8);
    drawText(x + 4, y + 144, "Password is saved unencrypted in flash.", 11, w - 8);
  }
  if (mmsg[0]) drawText(x + 4, y + h - 11, mmsg, strstr(mmsg, "Fail") || strstr(mmsg, "err") ? 13 : 15, w - 8);
}
static void mailCreds(const char *&u, const char *&p) { u = FL[F_MUSER].b; p = FL[F_MPASS].b; }
static void showMail(int idx) {
  const char *u, *p; mailCreds(u, p); char err[60] = "";
  int n = hw_mail_raw(FL[F_MPOP].b, u, p, mproto, mtotal - idx, aiResp, sizeof aiResp, err, sizeof err);
  if (n < 0) { snprintf(mmsg, sizeof mmsg, "Failed: %s", err); return; }
  int hl = snprintf(viewBuf, 600, "From: %s\nSubject: %s\nDate: %s\n\n", MH[idx].from, MH[idx].subj, MH[idx].date);
  int r = mimeText(aiResp, n, viewBuf + hl, 7500, 0, 0); if (r <= 0) r = mimeText(aiResp, n, viewBuf + hl, 7500, 0, 1);
  if (r <= 0) { strcpy(viewBuf + hl, "(no readable text in this message)"); r = strlen(viewBuf + hl); }
  viewLen = hl + r; sanitize(viewBuf, viewLen); cpy(viewName, MH[idx].subj, sizeof viewName); SCRL[A_VIEW] = 0; openApp(A_VIEW); mmsg[0] = 0;
}

// ---------------- Video ----------------
static char vurl[200] = "", vmsg[100] = "";
static void playVideo(const char *in) {
  while (*in == ' ') in++; if (!*in) return;
  if (!strncasecmp(in, "http://", 7) || !strncasecmp(in, "https://", 8)) cpy(vurl, in, sizeof vurl); else snprintf(vurl, sizeof vurl, "https://%s", in);
  snprintf(vmsg, sizeof vmsg, "Playing in the viewer window...");
}
static void drawVideo(int x, int y, int w, int h) {
  drawText(x + 6, y + 6, "Play a video from a URL", 10);
  drawText(x + 6, y + 24, "URL", 8); drawField(x + 34, y + 22, w - 40, F_VURL);
  drawBtn(x + 6, y + 40, 60, 12, "Play", ACT_VPLAY, 0); drawBtn(x + 70, y + 40, 80, 12, "Sample", ACT_VSAMPLE, 0, 12);
  if (vmsg[0]) drawText(x + 6, y + 58, vmsg, vurl[0] ? 15 : 11, w - 12);
  drawText(x + 6, y + 74, "Direct video files only: .mp4 / .webm / .mp3.", 11, w - 12);
  drawText(x + 6, y + 84, "It opens full screen in the viewer page and", 11, w - 12);
  drawText(x + 6, y + 94, "streams through the ESP32 (low bitrate best).", 11, w - 12);
  drawText(x + 6, y + 108, "YouTube/Netflix pages cannot be played.", 14, w - 12);
}
const char *ui_video() { return vurl; }

// ---------------- desktop, windows, taskbar ----------------
static void drawIcon(int a, int x, int y) {
  fillRect(x, y, 24, 24, 4); box(x, y, 24, 24, 7); fillRect(x + 1, y + 1, 22, 1, 6);
  switch (a) {
    case A_WIFI: for (int i = 0; i < 4; i++) fillRect(x + 4 + i * 5, y + 19 - (i + 1) * 4, 4, (i + 1) * 4, 10); break;
    case A_WEB: circ(x + 12, y + 12, 8, 10, false); fillRect(x + 4, y + 12, 17, 1, 10); fillRect(x + 12, y + 4, 1, 17, 10); circ(x + 12, y + 12, 4, 10, false); break;
    case A_FILES: fillRect(x + 4, y + 6, 8, 3, 14); fillRect(x + 4, y + 9, 16, 11, 14); fillRect(x + 4, y + 12, 16, 1, 4); break;
    case A_STORE: fillRect(x + 5, y + 10, 14, 10, 10); box(x + 8, y + 4, 8, 8, 10); break;
    case A_AI: fillRect(x + 3, y + 4, 18, 13, 10); fillRect(x + 6, y + 17, 3, 3, 10); drawText(x + 6, y + 7, "AI", 4); break;
    case A_MAIL: fillRect(x + 3, y + 6, 18, 13, 10); for (int i = 0; i < 9; i++) { pset(x + 3 + i, y + 6 + i / 2 + 1, 4); pset(x + 20 - i, y + 6 + i / 2 + 1, 4); } break;
    case A_VIDEO: fillRect(x + 3, y + 5, 18, 14, 10); for (int i = 0; i < 6; i++) fillRect(x + 9 + i, y + 8 + i, 1, 8 - 2 * i, 4); break;
    case A_SYS: circ(x + 12, y + 12, 7, 10, true); circ(x + 12, y + 12, 3, 4, true); fillRect(x + 11, y + 2, 3, 3, 10); fillRect(x + 11, y + 19, 3, 3, 10); fillRect(x + 2, y + 11, 3, 3, 10); fillRect(x + 19, y + 11, 3, 3, 10); break;
  }
}
static const int ICONAPPS[8] = {A_WIFI, A_WEB, A_FILES, A_STORE, A_AI, A_MAIL, A_VIDEO, A_SYS};
static const char *ICONLBL[8] = {"Wi-Fi", "Browser", "Files", "Store", "AI", "B-mail", "Video", "System"};
static void drawDeskFiles();
static void drawDesktop() {
  static const int seq[5] = {4, 3, 2, 1, 0};
  if (wallOn && WALL) memcpy(FB, WALL, sizeof FB); else
  for (int y = 0; y < FBH; y++) {
    int pos = y * 10 / FBH, k = pos / 2, a = seq[imin(k, 4)], b = seq[imin(k + 1, 4)];
    uint8_t *row = FB + y * (FBW / 2);
    if (pos & 1) memset(row, (y & 1) ? ((a << 4) | b) : ((b << 4) | a), FBW / 2); else memset(row, (a << 4) | a, FBW / 2);
  }
  curWin = 255;
  for (int i = 0; i < 8; i++) {
    int ix = 6 + (i / 4) * 52, iy = 6 + (i % 4) * 46; bool hv = over(ix, iy, 52, 42);
    if (hv) fillRect(ix, iy, 52, 42, 3);
    drawIcon(ICONAPPS[i], ix + 14, iy + 3); int tw = strlen(ICONLBL[i]) * 6; drawText(ix + (52 - tw) / 2 + 1, iy + 32, ICONLBL[i], 0); drawText(ix + (52 - tw) / 2, iy + 31, ICONLBL[i], 10);
    addHit(ix, iy, 52, 42, ACT_LAUNCH, ICONAPPS[i]);
  }
  drawDeskFiles();
}
static void drawWin(int a) {
  Win &w = WN[a]; bool top = topApp() == a; curWin = a;
  fillRect(w.x + 3, w.y + 3, w.w, w.h, 0);
  fillRect(w.x, w.y, w.w, w.h, 1); box(w.x, w.y, w.w, w.h, top ? 7 : 4);
  fillRect(w.x + 1, w.y + 1, w.w - 2, 13, top ? 5 : 3);
  const char *t = a == A_VIEW ? viewName : a == A_BAPP ? bappTitle : (a == A_WEB && pageTitle[0]) ? pageTitle : APPNAME[a];
  drawText(w.x + 6, w.y + 4, t, 10, w.w - 50);
  addHit(w.x, w.y, w.w, w.h, ACT_FOCUS, a); addHit(w.x + 1, w.y + 1, w.w - 2, 13, ACT_DRAG, a);
  int bx = w.x + w.w - 14; fillRect(bx, w.y + 2, 11, 10, over(bx, w.y + 2, 11, 10) ? 13 : 12); drawText(bx + 3, w.y + 3, "x", 10); addHit(bx, w.y + 2, 11, 10, ACT_CLOSE, a);
  bx -= 13; fillRect(bx, w.y + 2, 11, 10, over(bx, w.y + 2, 11, 10) ? 6 : 4); box(bx + 3, w.y + 4, 5, 5, 10); addHit(bx, w.y + 2, 11, 10, ACT_MAX, a);
  bx -= 13; fillRect(bx, w.y + 2, 11, 10, over(bx, w.y + 2, 11, 10) ? 6 : 4); fillRect(bx + 3, w.y + 8, 5, 2, 10); addHit(bx, w.y + 2, 11, 10, ACT_MIN, a);
  int x = w.x + 1, y = w.y + 15, ww = w.w - 2, hh = w.h - 16;
  cx0 = x; cy0 = y; cx1 = x + ww; cy1 = y + hh;
  switch (a) { case A_WIFI: drawWifi(x, y, ww, hh); break; case A_WEB: drawWeb(x, y, ww, hh); break; case A_FILES: drawFiles(x, y, ww, hh); break;
    case A_STORE: drawStore(x, y, ww, hh); break; case A_SYS: drawSys(x, y, ww, hh); break; case A_AI: drawAI(x, y, ww, hh); break; case A_MAIL: drawMail(x, y, ww, hh); break; case A_VIDEO: drawVideo(x, y, ww, hh); break;
    case A_VIEW: drawView(x, y, ww, hh); break; case A_BAPP: drawBapp(x, y, ww, hh); break; }
  cx0 = 0; cy0 = 0; cx1 = FBW; cy1 = FBH;
}
static void drawTaskbar() {
  curWin = 255; int ty = FBH - TASKH;
  fillRect(0, ty, FBW, TASKH, 0); fillRect(0, ty, FBW, 1, 5);
  bool hv = over(2, ty + 2, 46, 14);
  fillRect(2, ty + 2, 46, 14, menuOpen ? 6 : hv ? 6 : 5); drawText(8, ty + 6, "BeniOS", 10); addHit(2, ty + 2, 46, 14, ACT_START, 0);
  int bx = 54, tb = topApp();
  for (int i = 0; i < nz && bx < FBW - 120; i++) {
    int a = zord[i]; const char *n = a == A_VIEW ? viewName : a == A_BAPP ? bappTitle : APPNAME[a];
    fillRect(bx, ty + 2, 64, 14, (a == tb && !WN[a].min) ? 4 : 2); drawText(bx + 4, ty + 6, n, 9, 56); addHit(bx, ty + 2, 64, 14, ACT_TASK, a); bx += 66;
  }
  char ss[36], ip[24], tm[16]; int rs = 0; hw_sta_info(ss, sizeof ss, ip, sizeof ip, &rs); hw_time(tm, sizeof tm);
  int cx = FBW - 4 - (int)strlen(tm) * 6; drawText(cx, ty + 6, tm, 10);
  int on = hw_conn_state() == 2; int bxw = cx - 22;
  for (int b = 0; b < 4; b++) fillRect(bxw + b * 4, ty + 13 - b * 2, 3, b * 2 + 2, on && rs > -85 + b * 10 ? 7 : 12);
  if (hw_sd_ok()) drawText(bxw - 18, ty + 6, "SD", 15);
}
static void drawMenu() {
  if (!menuOpen) return; curWin = 255;
  int n = 8, mh = n * 14 + 8, my0 = FBH - TASKH - mh;
  fillRect(2, my0, 130, mh, 1); box(2, my0, 130, mh, 7);
  for (int i = 0; i < n; i++) {
    int iy = my0 + 4 + i * 14; if (over(4, iy, 126, 14)) fillRect(4, iy, 126, 14, 5);
    drawText(12, iy + 4, i == 3 ? "App Store" : ICONLBL[i], 10); addHit(4, iy, 126, 14, ACT_LAUNCH, ICONAPPS[i]);
  }
}

// ---------------- actions ----------------
static void act(int a, int arg) {
  switch (a) {
    case ACT_CLOSE: closeApp(arg); break;
    case ACT_MIN: WN[arg].min = true; break;
    case ACT_MAX: { Win &w = WN[arg]; if (!w.max) { w.px = w.x; w.py = w.y; w.pw = w.w; w.ph = w.h; w.x = 0; w.y = 0; w.w = FBW; w.h = FBH - TASKH; w.max = true; } else { w.x = w.px; w.y = w.py; w.w = w.pw; w.h = w.ph; w.max = false; } break; }
    case ACT_DRAG: if (!WN[arg].max) { dragApp = arg; dragDx = mx - WN[arg].x; dragDy = my - WN[arg].y; } break;
    case ACT_LAUNCH: openApp(arg); menuOpen = false;
      if (arg == A_WIFI && hw_scan_state() != 1) hw_scan_start();
      if (arg == A_WEB) focusF = F_URL; if (arg == A_STORE) focusF = F_SURL; if (arg == A_AI) focusF = aiKey[0] ? F_AIIN : F_AIKEY; if (arg == A_VIDEO) focusF = F_VURL; break;
    case ACT_START: menuOpen = !menuOpen; break;
    case ACT_TASK: if (WN[arg].min) { WN[arg].min = false; raiseWin(arg); } else if (topApp() == arg) WN[arg].min = true; else raiseWin(arg); break;
    case ACT_FLD: focusF = arg; break;
    case ACT_WSCAN: if (hw_scan_state() != 1) hw_scan_start(); break;
    case ACT_WPICK: { char s[36]; int r; bool sec; hw_scan_get(arg, s, sizeof s, &r, &sec); wsel = arg; fldSet(F_SSID, s); fldSet(F_PASS, "");
      if (sec) focusF = F_PASS; else { focusF = -1; wifiConnect(); } break; }
    case ACT_WCONN: wifiConnect(); break;
    case ACT_WFORGET: hw_forget(); break;
    case ACT_WBACK: if (hn > 0) { char u[160]; cpy(u, hist[--hn], sizeof u); nav(u, false); } break;
    case ACT_WGO: webGo(); break;
    case ACT_WHOME: if (pageBuf) { curUrl[0] = 0; hn = 0; fldSet(F_URL, ""); snprintf(pageBuf, PAGEMAX, "%s", HOME); pageLen = convertHtml(pageBuf, strlen(pageBuf), "https://duckduckgo.com/"); SCRL[A_WEB] = 0; wmsg[0] = 0; } break;
    case ACT_LINK: if (arg >= 0 && arg < linkN) nav(linkPool + linkOff[arg], true); break;
    case ACT_FENT: {
      if (arg < 0) { char *s = strrchr(fpath, '/'); if (s == fpath) strcpy(fpath, "/"); else *s = 0; loadDir(); smsg[0] = 0; break; }
      FEnt &f = FE[arg]; char p[150]; snprintf(p, sizeof p, "%s%s%s", fpath, strcmp(fpath, "/") ? "/" : "", f.name);
      if (f.dir) { cpy(fpath, p, sizeof fpath); loadDir(); } else openFile(p); break; }
    case ACT_FDEL: if (delArm == arg) { char p[150]; snprintf(p, sizeof p, "%s%s%s", fpath, strcmp(fpath, "/") ? "/" : "", FE[arg].name); hw_rm(p); loadDir(); } else delArm = arg; break;
    case ACT_FREF: loadDir(); loadDesk(); smsg[0] = 0; break;
    case ACT_DFILE: if (arg < ndk) { char p[100]; joinPath(p, sizeof p, "/desktop", DK[arg].name); openPath(p); } break;
    case ACT_FNEW: fnaming = !fnaming; if (fnaming) { fldSet(F_FNAME, ""); focusF = F_FNAME; } else focusF = -1; break;
    case ACT_FMK: { char nm[50]; int k = 0; for (const char *q = FL[F_FNAME].b; *q && k < 40; q++) if (isalnum((unsigned char)*q) || *q == ' ' || *q == '.' || *q == '_' || *q == '-') nm[k++] = *q; nm[k] = 0;
      while (k > 0 && nm[k - 1] == ' ') nm[--k] = 0; if (!k) { snprintf(smsg, sizeof smsg, "Type a folder name"); break; }
      char p[170]; joinPath(p, sizeof p, fpath, nm); if (hw_mkdir(p)) { snprintf(smsg, sizeof smsg, "Folder created"); fnaming = false; focusF = -1; loadDir(); loadDesk(); } else snprintf(smsg, sizeof smsg, "Failed (name exists?)"); break; }
    case ACT_SDEST: sApps = !sApps; break;
    case ACT_SGET: if (FL[F_SURL].n) { char u[200]; normUrl(FL[F_SURL].b, u, sizeof u); doDownload(u, FL[F_SNAME].b); } break;
    case ACT_SCAT: if (FL[F_CAT].n) { normUrl(FL[F_CAT].b, jobUrl, sizeof jobUrl); job = J_CAT; snprintf(smsg, sizeof smsg, "Loading catalog..."); } break;
    case ACT_SCATGET: if (arg < ncat) doDownload(CAT[arg].url, CAT[arg].name); break;
    case ACT_BAPP: bappClick(arg); break;
    case ACT_AISEND: aiSend(); break;
    case ACT_AICLR: aiLen = 0; aiLog[0] = 0; aiHn = 0; break;
    case ACT_AICFG: aiCfg = !aiCfg; focusF = aiCfg ? F_AIKEY : F_AIIN; break;
    case ACT_AISAVE: cpy(aiKey, FL[F_AIKEY].b, sizeof aiKey); if (FL[F_AIMODEL].n) cpy(aiModel, FL[F_AIMODEL].b, sizeof aiModel); hw_pref_set("gkey", aiKey); hw_pref_set("gmodel", aiModel); aiCfg = false; focusF = F_AIIN; break;
    case ACT_MTAB: mtab = arg; mmsg[0] = 0; break;
    case ACT_MREF: job = J_MLIST; snprintf(mmsg, sizeof mmsg, "Checking mail..."); break;
    case ACT_MOPEN: mopen = arg; job = J_MGET; snprintf(mmsg, sizeof mmsg, "Opening message..."); break;
    case ACT_MSEND: if (FL[F_MTO].n) { job = J_MSEND; snprintf(mmsg, sizeof mmsg, "Sending..."); } else snprintf(mmsg, sizeof mmsg, "Fail: add a recipient"); break;
    case ACT_MAUTO: mailAuto(); break;
    case ACT_MPROTO: mproto ^= 1; if (strchr(FL[F_MUSER].b, '@')) mailAuto(); break;
    case ACT_MSAVE: if (!FL[F_MPOP].n || !FL[F_MSMTP].n) mailAuto(); hw_pref_set("mproto", mproto ? "1" : "0"); hw_pref_set("muser", FL[F_MUSER].b); hw_pref_set("mpass", FL[F_MPASS].b); hw_pref_set("mpop", FL[F_MPOP].b); hw_pref_set("msmtp", FL[F_MSMTP].b); snprintf(mmsg, sizeof mmsg, "Saved."); break;
    case ACT_MPRESET: mailAuto(); break;
    case ACT_BGPICK: scanPics(); sysBg = true; wallMsg[0] = 0; break;
    case ACT_BGBACK: sysBg = false; break;
    case ACT_BGDEF: wallOn = false; wallPath[0] = 0; hw_pref_set("wall", ""); snprintf(wallMsg, sizeof wallMsg, "Default blue background"); break;
    case ACT_BGSET: if (arg < nbg) { ui_wall_request(BGL[arg]); sysBg = false; } break;
    case ACT_VPLAY: playVideo(FL[F_VURL].b); break;
    case ACT_VSAMPLE: fldSet(F_VURL, "https://www.w3schools.com/html/mov_bbb.mp4"); playVideo(FL[F_VURL].b); break;
  }
}
static void onDown() {
  bool mo = menuOpen;
  for (int i = nh - 1; i >= 0; i--) {
    Hit &h = HITS[i];
    if (mx >= h.x && mx < h.x + h.w && my >= h.y && my < h.y + h.h) {
      if (mo && h.act != ACT_LAUNCH && h.act != ACT_START) menuOpen = false;
      if (h.win != 255 && WN[h.win].open) { raiseWin(h.win); WN[h.win].min = false; }
      if (h.act == ACT_FPRESS || h.act == ACT_DPRESS) {
        dndPend = true; dndOn = false; dndX = mx; dndY = my; pendAct = h.act; pendArg = h.arg; dndPath[0] = 0;
        if (h.act == ACT_FPRESS && h.arg >= 0) { joinPath(dndPath, sizeof dndPath, fpath, FE[h.arg].name); cpy(dndName, FE[h.arg].name, sizeof dndName); }
        else if (h.act == ACT_DPRESS) { joinPath(dndPath, sizeof dndPath, "/desktop", DK[h.arg].name); cpy(dndName, DK[h.arg].name, sizeof dndName); }
        dirty = true; return;
      }
      int a = h.act, arg = h.arg; act(a, arg); dirty = true; return;
    }
  }
  menuOpen = false; focusF = -1; dirty = true;
}
static void fieldEnter() {
  switch (focusF) { case F_SSID: focusF = F_PASS; break; case F_PASS: wifiConnect(); break; case F_URL: webGo(); break;
    case F_SURL: case F_SNAME: act(ACT_SGET, 0); break; case F_CAT: act(ACT_SCAT, 0); break;
    case F_AIIN: aiSend(); break; case F_AIKEY: case F_AIMODEL: act(ACT_AISAVE, 0); break; case F_VURL: act(ACT_VPLAY, 0); break; case F_BAPP: runDirective("enter"); break; case F_FNAME: act(ACT_FMK, 0); break; }
}
static void scrollTop(int d) { int a = topApp(); if (a == A_WIFI || a == A_WEB || a == A_FILES || a == A_STORE || a == A_VIEW || a == A_AI) SCRL[a] = imax(0, SCRL[a] + d); }

// ---------------- public API ----------------
void ui_init() {
  pageBuf = (char *)malloc(PAGEMAX + 4);
  char t[140]; if (hw_pref_get("gkey", t, sizeof t)) cpy(aiKey, t, sizeof aiKey); if (hw_pref_get("gmodel", t, sizeof t) && t[0]) cpy(aiModel, t, sizeof aiModel);
  fldSet(F_AIMODEL, aiModel); fldSet(F_AIKEY, aiKey);
  if (hw_pref_get("mproto", t, sizeof t)) mproto = t[0] == '1'; if (hw_pref_get("muser", t, sizeof t)) fldSet(F_MUSER, t); if (hw_pref_get("mpass", t, sizeof t)) fldSet(F_MPASS, t);
  if (hw_pref_get("mpop", t, sizeof t)) fldSet(F_MPOP, t); if (hw_pref_get("msmtp", t, sizeof t)) fldSet(F_MSMTP, t);
  if (hw_pref_get("wall", t, sizeof t)) cpy(wallPath, t, sizeof wallPath);
  initCat(); loadDesk(); act(ACT_WHOME, 0); openApp(A_WIFI); hw_scan_start();
}
void ui_move(int x, int y) { mx = imax(0, imin(FBW - 1, x)); my = imax(0, imin(FBH - 1, y));
  if (dragApp >= 0) { Win &w = WN[dragApp]; w.x = imax(-w.w + 40, imin(FBW - 40, mx - dragDx)); w.y = imax(0, imin(FBH - TASKH - 14, my - dragDy)); }
  if (dndPend && !dndOn && dndPath[0] && abs(mx - dndX) + abs(my - dndY) > 5) dndOn = true;
  dirty = true; }
void ui_down() { onDown(); }
void ui_up() {
  dragApp = -1;
  if (dndPend) { bool on = dndOn; dndPend = false; dndOn = false; if (on) doDrop(); else if (pendAct == ACT_FPRESS) act(ACT_FENT, pendArg); else act(ACT_DFILE, pendArg); }
  dirty = true;
}
void ui_wheel(int d) { 
  for (int i = nz - 1; i >= 0; i--) { Win &w = WN[zord[i]]; if (!w.min && mx >= w.x && mx < w.x + w.w && my >= w.y && my < w.y + w.h) { int a = zord[i]; SCRL[a] = imax(0, SCRL[a] + d * 3); break; } }
  dirty = true; }
void ui_key(int code, bool special) {
  dirty = true; int top = topApp();
  if (!special) {
    if (focusF == F_MBODY && top == A_MAIL && code >= 32 && code < 127 && bodyN < 480) { bodyBuf[bodyN++] = code; return; }
    if (focusF >= 0 && focusF != F_MBODY && FOWN[focusF] == top && code >= 32 && code < 127 && FL[focusF].n < (focusF == F_BAPP ? 96 : 138)) { FL[focusF].b[FL[focusF].n++] = code; FL[focusF].b[FL[focusF].n] = 0; if (focusF == F_BAPP && bFieldVar >= 0) cpy(BSTR[bFieldVar], FL[F_BAPP].b, 100); }
    return;
  }
  if (code == 27) { menuOpen = false; focusF = -1; return; }
  if (focusF == F_MBODY && top == A_MAIL) { if (code == 8 && bodyN) bodyN--; else if (code == 13 && bodyN < 480) bodyBuf[bodyN++] = '\n'; return; }
  if (focusF >= 0 && FOWN[focusF] == top) {
    if (code == 8) { if (FL[focusF].n) FL[focusF].b[--FL[focusF].n] = 0; if (focusF == F_BAPP && bFieldVar >= 0) cpy(BSTR[bFieldVar], FL[F_BAPP].b, 100); return; }
    if (code == 13) { fieldEnter(); return; }
    if (code == 9) { if (focusF == F_SSID) focusF = F_PASS; else if (focusF == F_PASS) focusF = F_SSID; return; }
  }
  if (code == 38) scrollTop(-1); else if (code == 40) scrollTop(1); else if (code == 33) scrollTop(-12); else if (code == 34) scrollTop(12);
  else if (code == 36) { if (top >= 0) SCRL[top] = 0; } else if (code == 35) { if (top >= 0) SCRL[top] = 99999; }
}
// "m12:34,d,u,k65,s13,w1"
void ui_events(const char *s) {
  while (*s) {
    char t = *s++; int a = 0, b = 0; bool neg = false;
    if (*s == '-') { neg = true; s++; }
    while (*s >= '0' && *s <= '9') a = a * 10 + (*s++ - '0'); if (neg) a = -a;
    if (*s == ':') { s++; while (*s >= '0' && *s <= '9') b = b * 10 + (*s++ - '0'); }
    if (t == 'm') ui_move(a, b); else if (t == 'd') ui_down(); else if (t == 'u') ui_up();
    else if (t == 'v') { vurl[0] = 0; vmsg[0] = 0; } else if (t == 'k') ui_key(a, false); else if (t == 's') ui_key(a, true); else if (t == 'w') ui_wheel(a);
    while (*s && *s != ',') s++; if (*s == ',') s++;
  }
}
static uint32_t lastSig = 0xFFFFFFFF;
bool ui_needs_render(uint32_t now) {
  uint32_t sig = (hw_conn_state()) | (hw_scan_state() << 3) | ((hw_sd_ok() ? 1 : 0) << 6) | ((now / 500) << 8) | (hw_scan_n() << 20);
  if (sig != lastSig) { lastSig = sig; dirty = true; }
  return dirty;
}
void ui_render() {
  static bool deskSd = false; if (hw_sd_ok() != deskSd) { deskSd = hw_sd_ok(); loadDesk(); }
  if (wallPath[0] && !wallTried && hw_sd_ok()) { wallTried = true; loadWall(wallPath); }
  dirty = false; nh = 0; cx0 = 0; cy0 = 0; cx1 = FBW; cy1 = FBH;
  drawDesktop();
  for (int i = 0; i < nz; i++) if (!WN[zord[i]].min) drawWin(zord[i]);
  drawTaskbar(); drawMenu();
  if (dndOn) { int gw = (int)strlen(dndName) * 6 + 10; fillRect(mx + 8, my + 8, gw, 13, 5); box(mx + 8, my + 8, gw, 13, 10); drawText(mx + 13, my + 11, dndName, 10); }
}
bool ui_job_pending() { return job != J_NONE; }
void ui_run_job() {
  int j = job; job = J_NONE; char err[60] = "";
  if (j == J_FETCH || j == J_CAT) {
    char *buf = j == J_FETCH ? pageBuf : catBuf; int max = j == J_FETCH ? PAGEMAX : 4000;
    int n = buf ? hw_fetch(jobUrl, buf, max, err, sizeof err) : -1;
    if (j == J_FETCH) {
      if (n < 0) { snprintf(wmsg, sizeof wmsg, "Failed: %s", err); showText("<h2>Could not load page</h2><p>Is the Wi-Fi app connected to a network?"); }
      else { cpy(curUrl, jobUrl, sizeof curUrl); pageLen = convertHtml(pageBuf, n, curUrl); snprintf(wmsg, sizeof wmsg, "%d bytes, %d links", n, linkN); SCRL[A_WEB] = 0; }
    } else {
      if (n < 0) snprintf(smsg, sizeof smsg, "Failed: %s", err); else { catBuf[n] = 0; parseCatalog(catBuf); snprintf(smsg, sizeof smsg, "%d apps in catalog", ncat); SCRL[A_STORE] = 0; }
    }
  } else if (j == J_AI) {
    char m[80], url[160], sys[] = "You are the assistant built into BeniOS Lite, a tiny OS on an ESP32. Answer briefly in plain ASCII text, no markdown.";
    int w = snprintf(aiReq, sizeof aiReq, "{\"systemInstruction\":{\"parts\":[{\"text\":\"%s\"}]},\"generationConfig\":{\"maxOutputTokens\":600,\"thinkingConfig\":{\"thinkingBudget\":0}},\"contents\":[", sys);
    for (int i = 0; i < aiHn; i++) { char e[760]; jsonEsc(aiHist[i], e, sizeof e); w += snprintf(aiReq + w, sizeof aiReq - w, "%s{\"role\":\"%s\",\"parts\":[{\"text\":\"%s\"}]}", i ? "," : "", (i % 2) ? "model" : "user", e); }
    snprintf(aiReq + w, sizeof aiReq - w, "]}");
    snprintf(url, sizeof url, "https://generativelanguage.googleapis.com/v1beta/models/%s:generateContent", aiModel);
    char hd[200]; snprintf(hd, sizeof hd, "x-goog-api-key: %s\ncontent-type: application/json\n", aiKey);
    int code = 0, n = hw_http("POST", url, hd, aiReq, aiResp, sizeof aiResp, &code, err, sizeof err);
    char *txt = aiReq; int tl = -1;  // reuse request buffer for the answer
    if (n >= 0 && code == 200) tl = jsonGet(aiResp, "\"text\"", txt, sizeof aiReq);
    if (tl > 0) { aiAppend("AI: "); aiAppend(txt); aiAppend("\n\n"); aiPush(txt); }
    else {
      if (n >= 0 && jsonGet(aiResp, "\"message\"", m, sizeof m) >= 0) snprintf(txt, 200, "[error %d] %s\n\n", code, m); else snprintf(txt, 200, "[error] %s\n\n", n < 0 ? err : (code == 200 ? "empty answer (blocked or token limit)" : "unexpected reply"));
      aiAppend(txt); if (aiHn > 0 && aiHn % 2 == 1) aiHn--;
    }
    aiBusy = false;
  } else if (j == J_MLIST) {
    if (!FL[F_MPOP].n) mailAuto();
    int n = hw_mail_list(FL[F_MPOP].b, FL[F_MUSER].b, FL[F_MPASS].b, mproto, MH, 8, &mtotal, err, sizeof err);
    if (n < 0) { snprintf(mmsg, sizeof mmsg, "Failed: %s", err); mcount = 0; }
    else { mcount = n; for (int i = 0; i < n; i++) { shortFrom(MH[i].from); mimeWords(MH[i].subj); asciiFold(MH[i].subj, strlen(MH[i].subj)); asciiFold(MH[i].from, strlen(MH[i].from)); sanitize(MH[i].from, strlen(MH[i].from)); sanitize(MH[i].subj, strlen(MH[i].subj)); }
           snprintf(mmsg, sizeof mmsg, "%d messages in mailbox", mtotal); }
  } else if (j == J_WALL) { setWall(jobPath); if (hw_sd_ok() && !strcmp(fpath, "/")) smsg[0] = 0;
  } else if (j == J_MGET) { showMail(mopen);
  } else if (j == J_MSEND) {
    char subj[140]; cpy(subj, FL[F_MSUB].b, sizeof subj); bodyBuf[bodyN] = 0;
    if (hw_mail_send(FL[F_MSMTP].b, FL[F_MUSER].b, FL[F_MPASS].b, FL[F_MUSER].b, FL[F_MTO].b, subj, bodyBuf, err, sizeof err)) { snprintf(mmsg, sizeof mmsg, "Sent!"); bodyN = 0; FL[F_MSUB].n = 0; FL[F_MSUB].b[0] = 0; }
    else snprintf(mmsg, sizeof mmsg, "Failed: %s", err);
  } else if (j == J_DL || j == J_DLLINK) {
    if (j == J_DLLINK) { const char *q = strrchr(jobUrl, '/'); char nm[50]; cpy(nm, q ? q + 1 : "file", sizeof nm); char *qm = strchr(nm, '?'); if (qm) *qm = 0; snprintf(jobPath, sizeof jobPath, "/downloads/%s", nm); }
    int n = hw_sd_ok() ? hw_download(jobUrl, jobPath, err, sizeof err) : (cpy(err, "No SD card", sizeof err), -1);
    char *m = j == J_DL ? smsg : wmsg; int ml = j == J_DL ? sizeof smsg : sizeof wmsg;
    if (n < 0) snprintf(m, ml, "Failed: %s", err); else snprintf(m, ml, "Saved %s (%d KB)", jobPath, (n + 1023) / 1024);
    if (hw_sd_ok() && !strcmp(fpath, "/apps")) loadDir();
  }
  dirty = true;
}
