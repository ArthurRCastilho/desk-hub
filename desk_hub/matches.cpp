#include "matches.h"
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <time.h>
#include <ArduinoJson.h>
#include "config.h"
#include "display.h"
#include "input.h"
#include "menu.h"
#include "secrets.h"    // missing? copy secrets_example.h to secrets.h and fill it in
#include "sources.h"

// A match, already summarized
struct Match {
  char id[14];
  char home[6], away[6];
  char league[20];
  int homeGoals, awayGoals;   // -1 = no score yet
  char state;                 // 'p' not started, 'i' in progress, 'f' finished
  char status[16];            // "67'", "Intervalo", "Fim"...
  uint32_t startsAt;          // UTC, in seconds
};

struct Goal {
  char scorer[28];
  char minute[10];
  bool forHome;               // counts for the home team
  bool ownGoal, penalty;
};

static const int MAX_MATCHES = 24;
static Match matches[MAX_MATCHES];
static int numMatches = 0;
static int currentMatch = 0;
static int currentSource = 0;
static bool sourceOpen = false;       // false = choosing the source, true = viewing the matches
static bool loaded = false;
static bool fetching = false;
static char errorText[24] = "";

static const int MAX_GOALS = 20;
static const int GOAL_ROWS = 4;
static Goal goals[MAX_GOALS];
static int numGoals = 0;
static int firstGoalRow = 0;          // first visible row
static bool showGoals = false;        // goals screen open
static bool goalsReady = false;
static bool parseDetails = false;     // makes parseMatch() read the goals too

static uint32_t lastFetch = 0;
static uint32_t lastTouch = 0;
static uint32_t wifiSince = 0;
static bool wifiStarted = false;

// ---------- Text and dates ----------

static void copyText(char *dest, size_t size, const char *src) {
  snprintf(dest, size, "%s", src ? src : "");
  if (!src || strlen(src) < size) return;
  int i = strlen(dest);                       // truncated: do not leave half an accented letter at the end
  while (i > 0 && (dest[i - 1] & 0xC0) == 0x80) i--;
  if (i > 0 && (dest[i - 1] & 0x80)) dest[i - 1] = 0;
}

static uint32_t nowUtc() {
  time_t t = time(nullptr);
  return t > 1700000000 ? (uint32_t)t : 0;    // 0 = the clock is not set yet
}

static int32_t daysSince1970(int y, int m, int d) {
  y -= m <= 2;
  int32_t era = y / 400, yoe = y - era * 400;
  int32_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}

static uint32_t parseDate(const char *iso) {  // "2026-12-20T20:00Z"
  int y, m, d, h, mi;
  if (!iso || sscanf(iso, "%d-%d-%dT%d:%d", &y, &m, &d, &h, &mi) != 5) return 0;
  return (uint32_t)daysSince1970(y, m, d) * 86400UL + h * 3600UL + mi * 60UL;
}

// ---------- ESPN ----------

// Stores the goals of a match, with scorer and minute
static void storeGoals(JsonObject comp, const Match &match) {
  const char *homeId = "";
  for (JsonObject t : comp["competitors"].as<JsonArray>())
    if (strcmp(t["homeAway"] | "", "home") == 0) homeId = t["team"]["id"] | "";

  numGoals = 0;
  int homeCount = 0;
  for (JsonObject d : comp["details"].as<JsonArray>()) {
    if (!(d["scoringPlay"] | false) || (d["shootout"] | false) || numGoals >= MAX_GOALS) continue;
    Goal &g = goals[numGoals++];
    copyText(g.scorer, sizeof(g.scorer), d["athletesInvolved"][0]["shortName"] | "Gol");
    copyText(g.minute, sizeof(g.minute), d["clock"]["displayValue"]);
    g.ownGoal = d["ownGoal"] | false;
    g.penalty = d["penaltyKick"] | false;
    g.forHome = strcmp(d["team"]["id"] | "", homeId) == 0;
    if (g.forHome) homeCount++;
  }
  // An own goal may come with the team of whoever kicked it: if the count does not match the score, swap sides
  if (homeCount != match.homeGoals)
    for (int i = 0; i < numGoals; i++) if (goals[i].ownGoal) goals[i].forHome = !goals[i].forHome;
}

// Reads ONE match from the stream, keeping only the fields in use (the response is over 100 KB
// and does not fit in memory)
static bool parseMatch(Stream &stream, Match &match) {
  JsonDocument filter;
  filter["id"] = true;
  filter["date"] = true;
  filter["league"]["abbreviation"] = true;
  filter["status"]["displayClock"] = true;
  filter["status"]["type"]["state"] = true;
  filter["status"]["type"]["name"] = true;
  JsonObject c = filter["competitions"].add<JsonObject>();
  c["status"] = filter["status"];
  JsonObject t = c["competitors"].add<JsonObject>();
  t["homeAway"] = true;
  t["score"] = true;
  t["team"]["abbreviation"] = true;
  if (parseDetails) {
    t["team"]["id"] = true;
    JsonObject d = c["details"].add<JsonObject>();
    d["scoringPlay"] = d["shootout"] = d["ownGoal"] = d["penaltyKick"] = true;
    d["clock"]["displayValue"] = true;
    d["team"]["id"] = true;
    d["athletesInvolved"][0]["shortName"] = true;
  }

  JsonDocument doc;
  if (deserializeJson(doc, stream, DeserializationOption::Filter(filter),
                      DeserializationOption::NestingLimit(20))) return false;

  JsonObject comp = doc["competitions"][0];
  if (comp.isNull()) return false;
  match = Match();
  copyText(match.id, sizeof(match.id), doc["id"]);
  copyText(match.league, sizeof(match.league), doc["league"]["abbreviation"]);
  match.startsAt = parseDate(doc["date"]);
  match.homeGoals = match.awayGoals = -1;
  for (JsonObject t : comp["competitors"].as<JsonArray>()) {
    const char *side = t["homeAway"] | "";
    bool isHome = strcmp(side, "home") == 0;
    copyText(isHome ? match.home : match.away, sizeof(match.home), t["team"]["abbreviation"]);
    JsonVariant score = t["score"];           // text or { "displayValue": text }
    const char *scoreText = score.is<JsonObject>() ? score["displayValue"].as<const char *>() : score.as<const char *>();
    if (scoreText && *scoreText) (isHome ? match.homeGoals : match.awayGoals) = atoi(scoreText);
  }

  JsonObject st = doc["status"].is<JsonObject>() ? doc["status"].as<JsonObject>() : comp["status"].as<JsonObject>();
  const char *state = st["type"]["state"] | "pre";
  const char *name = st["type"]["name"] | "";
  match.state = state[0] == 'i' ? 'i' : strcmp(state, "post") == 0 ? 'f' : 'p';
  if (strstr(name, "POSTPONED"))      { copyText(match.status, sizeof(match.status), "Adiado"); match.state = 'f'; match.homeGoals = match.awayGoals = -1; }
  else if (strstr(name, "CANCEL"))    { copyText(match.status, sizeof(match.status), "Cancelado"); match.state = 'f'; match.homeGoals = match.awayGoals = -1; }
  else if (strstr(name, "HALFTIME"))  copyText(match.status, sizeof(match.status), "Intervalo");
  else if (match.state == 'i')        copyText(match.status, sizeof(match.status), st["displayClock"] | "Ao vivo");
  else if (strstr(name, "PEN"))       copyText(match.status, sizeof(match.status), "Fim (penaltis)");
  else if (match.state == 'f')        copyText(match.status, sizeof(match.status), "Fim");
  if (parseDetails) storeGoals(comp, match);
  return true;
}

// Downloads "path" and reads up to "maxCount" matches from the "key" list (nullptr = the response is a single match).
// Returns how many were read, or -1 on error.
static int download(const char *path, const char *key, Match *dest, int maxCount) {
  char url[128];
  snprintf(url, sizeof(url), "https://site.api.espn.com/apis/site/v2/sports/soccer/%s", path);
  WiFiClientSecure client;
  client.setInsecure();                       // public data: the certificate is not checked
  HTTPClient http;
  http.useHTTP10(true);                       // plain response, not chunked
  http.setTimeout(8000);
  if (!http.begin(client, url)) { copyText(errorText, sizeof(errorText), "Sem conexao"); return -1; }
  int code = http.GET();
  if (code != 200) {
    if (code > 0) snprintf(errorText, sizeof(errorText), "Erro %d no site", code);
    else          copyText(errorText, sizeof(errorText), "Sem resposta");
    http.end();
    return -1;
  }
  Stream &stream = http.getStream();
  int n = 0;
  if (!key) {
    if (parseMatch(stream, dest[0])) n = 1;
  } else if (stream.find(key) && stream.find("[")) {
    while (n < maxCount && parseMatch(stream, dest[n])) {
      n++;
      yield();
      if (!stream.findUntil(",", "]")) break;
    }
  }
  http.end();
  return n;
}

static bool isLive(const Match &m) {
  uint32_t now = nowUtc();
  return m.state == 'i' || (m.state == 'p' && now && m.startsAt && now >= m.startsAt && now < m.startsAt + 4 * 3600UL);
}

static bool anyLive() {
  for (int i = 0; i < numMatches; i++) if (isLive(matches[i])) return true;
  return false;
}

// Score of a single match; returns true if it worked
static bool refreshMatch(Match &m) {
  char path[48];
  snprintf(path, sizeof(path), "all/scoreboard/%s", m.id);
  static Match fresh;
  if (download(path, nullptr, &fresh, 1) == 1) {
    copyText(fresh.league, sizeof(fresh.league), m.league);
    m = fresh;
    return true;
  }
  if (!errorText[0]) copyText(errorText, sizeof(errorText), "Dados incompletos");
  return false;
}

static void fetchMatches() {
  const Source &source = SOURCES[currentSource];
  char path[48];
  bool ok = false;
  errorText[0] = 0;

  if (source.type == LEAGUE) {
    snprintf(path, sizeof(path), "%s/scoreboard", source.code);
    int n = download(path, "\"events\"", matches, MAX_MATCHES);
    if (n >= 0) { numMatches = n; ok = true; }
  } else if (loaded && anyLive()) {
    for (int i = 0; i < numMatches; i++) if (isLive(matches[i])) refreshMatch(matches[i]);
    ok = errorText[0] == 0;
  } else {
    static Match found[2];
    int total = 0;
    snprintf(path, sizeof(path), "all/teams/%s/schedule", source.code);    // last match
    int a = download(path, "\"events\"", &found[0], 1);
    if (a > 0) total = 1;
    snprintf(path, sizeof(path), "all/teams/%s", source.code);             // next match
    int b = download(path, "\"nextEvent\"", &found[total], 1);
    if (b > 0 && !(total == 1 && strcmp(found[0].id, found[1].id) == 0)) total++;
    if (a >= 0 || b >= 0) {
      errorText[0] = 0;
      ok = true;
      for (int i = 0; i < total; i++) {
        matches[i] = found[i];
        if (isLive(matches[i])) refreshMatch(matches[i]);
      }
      numMatches = total;
    }
  }

  if (ok && !loaded) {                        // starts at the live match; otherwise, at the next one
    currentMatch = 0;
    int next = -1, live = -1;
    for (int i = numMatches - 1; i >= 0; i--) {
      if (isLive(matches[i])) live = i;
      else if (matches[i].state == 'p') next = i;
    }
    if (live >= 0) currentMatch = live;
    else if (next >= 0) currentMatch = next;
    loaded = true;
  }
  if (currentMatch >= numMatches) currentMatch = numMatches > 0 ? numMatches - 1 : 0;
}

// ---------- Wi-Fi and updates ----------

void matchesBegin() {
  WiFi.mode(WIFI_OFF);
}

static void startWifi() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  configTime(0, 0, "pool.ntp.org", "a.ntp.br");
  wifiStarted = true;
  wifiSince = millis();
}

// "NOME_DO_WIFI" is the placeholder in secrets_example.h
static bool wifiConfigured() { return strcmp(WIFI_NAME, "NOME_DO_WIFI") != 0; }

// Called nonstop while the matches screen is open
void matchesUpdate() {
  if (!wifiConfigured()) return;
  if (!wifiStarted) startWifi();
  if (!sourceOpen || WiFi.status() != WL_CONNECTED) return;

  uint32_t t = millis();
  uint32_t interval = anyLive() || errorText[0] ? 60000UL : 600000UL;
  if (showGoals) {                            // fetches only the open match, with its goals
    bool firstTime = !goalsReady && !errorText[0];
    if (!firstTime && (goalsReady && !isLive(matches[currentMatch]))) return;
    if (!firstTime && (t - lastFetch < 60000UL || t - lastTouch < 3000)) return;
    fetching = true;
    drawScreen();
    errorText[0] = 0;
    parseDetails = true;
    if (refreshMatch(matches[currentMatch])) goalsReady = true;
    parseDetails = false;
    fetching = false;
    lastFetch = millis();
    return;
  }
  bool first = !loaded && !errorText[0];
  if (!first && t - lastFetch < interval) return;
  if (!first && t - lastTouch < 3000) return;    // do not freeze right when the user is moving around

  fetching = true;
  drawScreen();
  fetchMatches();
  fetching = false;
  lastFetch = millis();
}

// ---------- Screens ----------

static void formatWhen(const Match &m, char *text, size_t size) {
  if (m.state != 'p') { copyText(text, size, m.status); return; }
  if (!m.startsAt) { copyText(text, size, "A definir"); return; }
  time_t local = (time_t)m.startsAt + TIMEZONE_HOURS * 3600L;
  struct tm d;
  gmtime_r(&local, &d);
  uint32_t now = nowUtc();
  long days = now ? (long)(local / 86400) - (long)(((time_t)now + TIMEZONE_HOURS * 3600L) / 86400) : 99;
  if (days == 0)      snprintf(text, size, "Hoje %02d:%02d", d.tm_hour, d.tm_min);
  else if (days == 1) snprintf(text, size, "Amanhã %02d:%02d", d.tm_hour, d.tm_min);
  else                snprintf(text, size, "%02d/%02d %02d:%02d", d.tm_mday, d.tm_mon + 1, d.tm_hour, d.tm_min);
}

static void drawTeam(int centerX, const char *text) {
  lcd.setFont(u8g2_font_helvB12_tf);
  if (lcd.getUTF8Width(text) > 40) lcd.setFont(u8g2_font_helvB08_tf);   // long abbreviation
  lcd.drawUTF8(centerX - lcd.getUTF8Width(text) / 2, 33, text);
}

// Home team goals on the left, away team on the right. (P) = penalty, (C) = own goal
static void drawGoals() {
  const Match &m = matches[currentMatch];
  char text[48];
  snprintf(text, sizeof(text), "%s %d-%d %s", m.home, max(m.homeGoals, 0), max(m.awayGoals, 0), m.away);
  drawTitleBar(text, firstGoalRow / GOAL_ROWS, goalsReady && numGoals > GOAL_ROWS ? (numGoals + GOAL_ROWS - 1) / GOAL_ROWS : 0);
  if (!goalsReady || numGoals == 0) {
    drawCentered(38, !goalsReady ? (errorText[0] && !fetching ? errorText : "Buscando gols...")
                     : m.homeGoals + m.awayGoals > 0 ? "Sem detalhes" : "Sem gols");
    return;
  }
  for (int i = 0; i < GOAL_ROWS && firstGoalRow + i < numGoals; i++) {
    const Goal &g = goals[firstGoalRow + i];
    snprintf(text, sizeof(text), "%s %s%s", g.minute, g.scorer, g.ownGoal ? " (C)" : g.penalty ? " (P)" : "");
    lcd.setFont(u8g2_font_6x12_te);
    if (lcd.getUTF8Width(text) > 126) lcd.setFont(u8g2_font_5x8_tf);
    lcd.drawUTF8(g.forHome ? 1 : 127 - lcd.getUTF8Width(text), 23 + i * 12, text);
  }
}

void matchesDraw() {
  bool connected = WiFi.status() == WL_CONNECTED;
  if (!wifiConfigured()) {
    drawTitleBar("JOGOS", 0, 0);
    drawCentered(33, "Falta o Wi-Fi");
    lcd.setFont(u8g2_font_5x8_tf);
    drawCentered(48, "preencha WIFI_NAME e");
    drawCentered(58, "WIFI_PASSWORD no codigo");
  } else if (!sourceOpen) {
    drawTitleBar("JOGOS", currentSource, NUM_SOURCES);
    lcd.setFont(u8g2_font_helvB12_tf);
    drawCentered(38, SOURCES[currentSource].name);
    lcd.setFont(u8g2_font_6x12_tf);
    if (currentSource > 0)               lcd.drawUTF8(0, 36, "<");
    if (currentSource < NUM_SOURCES - 1) lcd.drawUTF8(122, 36, ">");
    lcd.setFont(u8g2_font_5x8_tf);
    drawCentered(61, SOURCES[currentSource].type == TEAM ? "clique:ver o time" : "clique:ver a rodada");
  } else if (showGoals) {
    drawGoals();
  } else {
    drawTitleBar(SOURCES[currentSource].name, currentMatch, numMatches);
    if (!loaded || numMatches == 0) {
      const char *msg = "Buscando...";
      if (!connected) msg = millis() - wifiSince > 20000 ? "Wi-Fi não conectou" : "Conectando...";
      else if (errorText[0] && !fetching) msg = errorText;
      else if (loaded) msg = "Sem jogos agora";
      drawCentered(38, msg);
    } else {
      const Match &m = matches[currentMatch];
      char text[24];
      drawTeam(22, m.home);
      drawTeam(105, m.away);
      if (m.homeGoals >= 0 && m.awayGoals >= 0 && m.state != 'p') {
        snprintf(text, sizeof(text), "%d-%d", m.homeGoals, m.awayGoals);
        lcd.setFont(m.homeGoals > 9 || m.awayGoals > 9 ? u8g2_font_helvB12_tf : u8g2_font_logisoso18_tf);
        drawCentered(36, text);
      } else {
        drawCentered(33, "x");
      }
      lcd.setFont(u8g2_font_6x12_tf);
      formatWhen(m, text, sizeof(text));
      int w = lcd.getUTF8Width(text);
      if (m.state == 'i') {                   // live: inverted highlight
        lcd.drawRBox(64 - w / 2 - 4, 40, w + 8, 12, 2);
        lcd.setDrawColor(0);
      }
      drawCentered(50, text);
      lcd.setDrawColor(1);
      lcd.setFont(u8g2_font_5x8_tf);
      if (m.homeGoals >= 0 && m.state != 'p') {
        snprintf(text, sizeof(text), "%s%sclique:gols", m.league, m.league[0] ? "  " : "");
        if (strlen(m.league) > 11) copyText(text, sizeof(text), "clique:gols");
      } else copyText(text, sizeof(text), m.league);
      drawCentered(62, fetching ? "atualizando..." : !connected ? "sem Wi-Fi" : errorText[0] ? errorText : text);
    }
  }
  if (buttonHeldMs() >= 1000) {
    lcd.setDrawColor(0);
    lcd.drawBox(0, 53, 128, 11);
    lcd.setDrawColor(1);
    lcd.setFont(u8g2_font_5x8_tf);
    drawCentered(62, sourceOpen ? "solte:voltar segure:menu" : "segure:menu");
  }
}

void matchesButton(int event) {
  lastTouch = millis();
  if (event == BUTTON_CLICK && !sourceOpen) {   // opens the team or league
    sourceOpen = true;
    loaded = false;
    numMatches = currentMatch = 0;
    errorText[0] = 0;
  } else if (showGoals) {                       // click or hold: back to the match
    showGoals = false;
    errorText[0] = 0;
  } else if (event == BUTTON_CLICK && numMatches > 0 && matches[currentMatch].state != 'p'
             && matches[currentMatch].homeGoals >= 0 && WiFi.status() == WL_CONNECTED) {
    showGoals = true;                           // live or finished match: shows the goals
    goalsReady = false;
    numGoals = firstGoalRow = 0;
    errorText[0] = 0;
  } else if (event == BUTTON_CLICK) {           // refreshes right away
    if (WiFi.status() != WL_CONNECTED) startWifi();
    else { lastFetch = millis() - 600000UL; lastTouch = millis() - 3000; }
  } else if (event == BUTTON_HOLD) {
    sourceOpen = false;
  }
}

void matchesJoystick(int step) {
  lastTouch = millis();
  if (!sourceOpen) currentSource = constrain(currentSource + step, 0, NUM_SOURCES - 1);
  else if (showGoals) {
    int row = firstGoalRow + step * GOAL_ROWS;
    if (row >= 0 && row < numGoals) firstGoalRow = row;
  }
  else if (numMatches > 0) currentMatch = constrain(currentMatch + step, 0, numMatches - 1);
}

void matchesIcon(int x, int y, int color) {
  lcd.setDrawColor(color);
  lcd.drawCircle(x, y, 12);
  lcd.drawCircle(x, y, 11);
  lcd.drawDisc(x, y, 4);
  lcd.drawLine(x, y - 4, x, y - 11);
  lcd.drawLine(x - 4, y - 1, x - 11, y - 4);
  lcd.drawLine(x + 4, y - 1, x + 11, y - 4);
  lcd.drawLine(x - 3, y + 3, x - 7, y + 9);
  lcd.drawLine(x + 3, y + 3, x + 7, y + 9);
}
