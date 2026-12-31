/*
 * HexMaster – Hexpodrobot központi vezérlő (ESP32-S3), lánc-kiegészítő modulokhoz
 * (a modulok gyári szervókat vezérelnek, és visszaküldik a pozíciót és az áramot)
 *
 * Beállító és tesztprogram az Arduino IDE soros monitorához
 * (115200 baud, sorvége: "Új sor"). A járásvezérlés erre épül majd.
 *
 * Arduino IDE: alaplap "ESP32S3 Dev Module", arduino-esp32 3.x
 * Bekötés (egy lánc):
 *   GPIO17 (TX) -> az első modul DATA BE ere (4. ér), 100 Ohm soros ellenállással
 *   GPIO18 (RX) <- a lánc visszatérő ere (3. ér)
 *   GND közös. Az utolsó modul KI csatlakozóján lezáró: 3. és 4. ér összekötve.
 *
 * A szervókra a láncbeli helyükkel hivatkozunk: 0 = az első a vezérlő után.
 * Lábanként 3 szervó sorban: csípő, comb, lábszár -> az 1. láb 0,1,2; a 2. láb 3,4,5 ...
 *
 * Parancsok (szög fokban, tizedes ponttal):
 *   sugo                        – parancslista
 *   felsorol                    – a lánc hossza, minden modul megtudja a helyét
 *   allapot [n]                 – egy vagy az összes modul állapota
 *   nyomatek <n|*> <0|1>        – nyomaték be/ki
 *   mozgat <n> <szög> [ms]      – pl. mozgat 1 45.5 500
 *   azonosit <n>                – a modul LED-je 3 s-ig fehéren villog
 *   torol <n|*>                 – hibák törlése (piros LED után)
 *   olvas <n> <cím> <hossz>     – nyers regiszterolvasás (cím lehet 0x..)
 *   ir <n> <cím> <érték> [1|2]  – regiszter írása 1 vagy 2 bájton
 *   kalibral <n>                – a potméter-visszajelzés beállítása a szervójelhez
 *                                 (a szervó -45, +45 és 0 fokra áll; szabad mozgástér kell!)
 *   kozep <n> <us>              – a 0 fokhoz tartozó impulzus (mechanikai középállás)
 *   irany <n> <0|1>             – forgásirány megfordítása (utána: kalibral)
 *   lab <láb> <x> <y> <z> [ms]  – inverz kinematika egy lábra (mm), pl. lab 1 91 0 -70 800
 *   figyel <0|1>                – állapot kiírása 0,5 s-onként
 */
#include "HexChain.h"
#include "LegIK.h"

constexpr int CHAIN_RX = 18;
constexpr int CHAIN_TX = 17;
constexpr uint32_t FRAME_PERIOD_MS = 20;     // 50 Hz; a szervók watchdogja 200 ms

HexChain chain;
LegGeom geom;
uint8_t count = 0;
ChainCmd cmd[MAX_SERVOS];
ChainStatus st[MAX_SERVOS];
bool stOk = false;
uint32_t lastFrame = 0, pauseUntil = 0, identUntil[MAX_SERVOS];
bool watch = false;
uint32_t lastWatch = 0;

static void serviceChain();

static long toInt(const String &s) { return strtol(s.c_str(), nullptr, 0); }

static int split(const String &line, String *tok, int maxTok) {
  int n = 0, i = 0;
  while (i < (int)line.length() && n < maxTok) {
    while (i < (int)line.length() && line[i] == ' ') i++;
    int j = i;
    while (j < (int)line.length() && line[j] != ' ') j++;
    if (j > i) tok[n++] = line.substring(i, j);
    i = j;
  }
  return n;
}

static void printErrors(uint8_t e) {
  if (!e) { Serial.print("nincs"); return; }
  const char *names[8] = { "feszültség", "szöghatár", "túlmelegedés", "tartomány",
                           "ellenőrzőösszeg", "túlterhelés", "utasítás", "meghajtó/watchdog" };
  bool first = true;
  for (int b = 0; b < 8; b++) if (e & (1 << b)) {
    if (!first) Serial.print(", ");
    Serial.print(names[b]); first = false;
  }
}

static void printStatus(uint8_t i) {
  const ChainStatus &s = st[i];
  Serial.printf("#%2u: %7.1f fok  %5d mA  %4.1f V  %3u C  %s%s%s%s hiba: ",
                i, s.pos_x10 / 10.0, s.current_ma, s.voltage_x10 / 10.0, s.temp_c,
                (s.info & SI_TORQUE) ? "nyomaték " : "",
                (s.info & SI_MOVING) ? "mozog " : "",
                (s.info & SI_WARN) ? "FIGYELMEZTETÉS " : "",
                (s.info & SI_PREV_BAD) ? "HIBÁS-KERET " : "");
  printErrors(s.error);
  Serial.println();
}

// Beállítás írása után szünet a MOVE keretekben, hogy a szervó flash-be menthessen
static void pauseForSave() { pauseUntil = millis() + 400; }

static bool needIdx(const String &t, uint8_t &i) {
  i = uint8_t(toInt(t));
  if (i >= count) { Serial.printf("Nincs %u. modul (a lánc hossza %u). Előbb: felsorol\n", i, count); return false; }
  return true;
}

static void help() {
  Serial.println(F("Parancsok: sugo, felsorol, allapot, nyomatek, mozgat, azonosit, torol,"));
  Serial.println(F("           olvas, ir, kalibral, kozep, irany, lab, figyel  (részletek a forrás elején)"));
}

static void handle(const String &line) {
  String t[8];
  int n = split(line, t, 8);
  if (n == 0) return;
  String c = t[0];
  c.toLowerCase();
  uint8_t i;

  if (c == "sugo" || c == "help") { help(); return; }

  if (c == "felsorol") {
    count = chain.enumerate();
    if (count > MAX_SERVOS) count = MAX_SERVOS;
    Serial.printf("A láncban %u modul van.\n", count);
    for (uint8_t k = 0; k < count; k++) { cmd[k] = ChainCmd(); identUntil[k] = 0; }
    return;
  }
  if (c == "figyel" && n >= 2) { watch = toInt(t[1]) != 0; return; }

  if (c == "allapot") {
    if (!stOk) { Serial.println("Még nincs állapot (felsorol, és fusson a lánc)."); return; }
    if (n >= 2) { if (needIdx(t[1], i)) printStatus(i); }
    else for (uint8_t k = 0; k < count; k++) printStatus(k);
    return;
  }

  if (n < 2) { Serial.println("Hiányzó szervószám."); return; }

  if (c == "nyomatek" && n >= 3) {
    bool on = toInt(t[2]) != 0;
    if (t[1] == "*") { for (uint8_t k = 0; k < count; k++) cmd[k].flags = on ? (cmd[k].flags | MF_TORQUE) : (cmd[k].flags & ~MF_TORQUE); }
    else if (needIdx(t[1], i)) cmd[i].flags = on ? (cmd[i].flags | MF_TORQUE) : (cmd[i].flags & ~MF_TORQUE);
    Serial.println("OK");
  }
  else if (c == "mozgat" && n >= 3) {
    if (!needIdx(t[1], i)) return;
    cmd[i].pos_x10 = int16_t(lroundf(t[2].toFloat() * 10));
    cmd[i].time_ms = n >= 4 ? uint16_t(toInt(t[3])) : 0;
    cmd[i].flags |= MF_TORQUE;
    Serial.println("OK");
  }
  else if (c == "azonosit") {
    if (needIdx(t[1], i)) { identUntil[i] = millis() + 3000; Serial.println("A modul LED-je 3 s-ig fehéren villog."); }
  }
  else if (c == "torol") {
    if (t[1] == "*") { for (uint8_t k = 0; k < count; k++) cmd[k].flags |= MF_CLEAR_ERR; }
    else if (needIdx(t[1], i)) cmd[i].flags |= MF_CLEAR_ERR;
    Serial.println("OK (a következő kerettel törlődik)");
  }
  else if (c == "olvas" && n >= 4) {
    if (!needIdx(t[1], i)) return;
    uint8_t a = uint8_t(toInt(t[2])), len = uint8_t(toInt(t[3])), d[32], e = 0;
    if (len > 32) len = 32;
    if (chain.regRead(i, a, len, d, &e)) {
      for (uint8_t k = 0; k < len; k++) Serial.printf("0x%02X: %3u (0x%02X)\n", a + k, d[k], d[k]);
    } else { Serial.print("Nincs válasz vagy hiba: "); printErrors(e); Serial.println(); }
  }
  else if (c == "ir" && n >= 4) {
    if (!needIdx(t[1], i)) return;
    uint8_t a = uint8_t(toInt(t[2]));
    long v = toInt(t[3]);
    bool two = n >= 5 && toInt(t[4]) == 2;
    uint8_t d[2] = { uint8_t(v), uint8_t(v >> 8) }, e = 0;
    if (a < Reg::EEPROM_END) { cmd[i].flags &= ~MF_TORQUE; pauseForSave(); }
    if (chain.regWrite(i, a, d, two ? 2 : 1, &e)) Serial.println("OK");
    else { Serial.print("Nincs válasz vagy hiba: "); printErrors(e); Serial.println(); }
  }
  else if (c == "kalibral") {
    if (!needIdx(t[1], i)) return;
    uint8_t dir = 0;
    if (!chain.regRead(i, Reg::DIRECTION, 1, &dir)) { Serial.println("Nincs válasz."); return; }
    const int16_t ang[3] = { -450, 450, 0 };
    int16_t raw[3];
    for (uint8_t k = 0; k < 3; k++) {
      cmd[i].pos_x10 = ang[k]; cmd[i].time_ms = 600; cmd[i].flags |= MF_TORQUE;
      uint32_t t0 = millis();
      while (millis() - t0 < 1500) { serviceChain(); }  // a MOVE keretek közben is mennek
      if (!chain.read16(i, Reg::POT_RAW, raw[k])) { Serial.println("Nincs válasz."); return; }
      Serial.printf("  %+.1f fok: ADC-összeg %d\n", ang[k] / 10.0, raw[k]);
    }
    if (abs(raw[1] - raw[0]) < 200) { Serial.println("Túl kicsi a változás: be van kötve a potméter csúszkája?"); return; }
    int32_t span = dir ? -900 : 900;                     // +45 - (-45) fok, a firmware irány-szabálya szerint
    int32_t scale = span * 16368L / (raw[1] - raw[0]);
    cmd[i].flags &= ~MF_TORQUE;
    chain.write8(i, Reg::TORQUE, 0);
    delay(30);
    bool ok = chain.write16(i, Reg::POT_ZERO, raw[2]) && chain.write16(i, Reg::POT_SCALE, int16_t(scale));
    pauseForSave();
    Serial.printf("%s nullpont = %d, skála = %ld\n", ok ? "Kész:" : "Hiba az írásnál:", raw[2], (long)scale);
  }
  else if (c == "kozep" && n >= 3) {
    if (!needIdx(t[1], i)) return;
    cmd[i].flags &= ~MF_TORQUE;
    chain.write8(i, Reg::TORQUE, 0);
    delay(30);
    Serial.println(chain.write16(i, Reg::PULSE_CENTER, int16_t(toInt(t[2]))) ? "OK (utána: kalibral)" : "Nincs válasz.");
    pauseForSave();
  }
  else if (c == "irany" && n >= 3) {
    if (!needIdx(t[1], i)) return;
    cmd[i].flags &= ~MF_TORQUE;
    chain.write8(i, Reg::TORQUE, 0);
    Serial.println(chain.write8(i, Reg::DIRECTION, toInt(t[2]) ? 1 : 0) ? "OK" : "Nincs válasz.");
    pauseForSave();
  }
  else if (c == "lab" && n >= 5) {
    uint8_t leg = uint8_t(toInt(t[1]));
    uint8_t base = uint8_t((leg - 1) * 3);
    if (leg < 1 || base + 2 >= count) { Serial.println("Nincs ilyen láb a láncban."); return; }
    LegAngles a;
    if (!legIK(geom, t[2].toFloat(), t[3].toFloat(), t[4].toFloat(), a)) {
      Serial.println("A pont nem érhető el."); return;
    }
    uint16_t ms = n >= 6 ? uint16_t(toInt(t[5])) : 500;
    int16_t p[3] = { a.coxa_x10, a.femur_x10, a.tibia_x10 };
    for (uint8_t k = 0; k < 3; k++) { cmd[base + k].pos_x10 = p[k]; cmd[base + k].time_ms = ms; cmd[base + k].flags |= MF_TORQUE; }
    Serial.printf("Láb %u: csípő %.1f, comb %.1f, lábszár %.1f fok, %u ms\n",
                  leg, a.coxa_x10 / 10.0, a.femur_x10 / 10.0, a.tibia_x10 / 10.0, ms);
  }
  else {
    Serial.println("Ismeretlen parancs vagy hiányzó paraméter. \"sugo\" = lista.");
  }
}

static void serviceChain() {
  // MOVE keret 50 Hz-en, amíg van lánc és nincs mentési szünet
  uint32_t now = millis();
  if (count && now - lastFrame >= FRAME_PERIOD_MS && (int32_t)(now - pauseUntil) >= 0) {
    lastFrame = now;
    for (uint8_t k = 0; k < count; k++) {
      if (identUntil[k] && (int32_t)(now - identUntil[k]) < 0) cmd[k].flags |= MF_IDENTIFY;
      else { cmd[k].flags &= ~MF_IDENTIFY; identUntil[k] = 0; }
    }
    uint8_t back = 0;
    bool ok = chain.move(cmd, count, st, back);
    for (uint8_t k = 0; k < count; k++) cmd[k].flags &= ~MF_CLEAR_ERR;   // egyszeri
    if (ok && back == count) stOk = true;
    else if (ok) Serial.printf("Figyelem: %u modul helyett %u állapot jött vissza.\n", count, back);
    else { static uint32_t lastMsg = 0; if (now - lastMsg > 1000) { lastMsg = now; Serial.println("Nem jött vissza a keret: szakadás vagy hibás modul a láncban (nézd a LED-eket)."); } }
  }

}

void setup() {
  Serial.begin(115200);
  delay(500);
  chain.begin(Serial1, CHAIN_RX, CHAIN_TX, 1000000);
  Serial.println("HexMaster lánc-teszt. Írd be: felsorol, utána: sugo");
}

void loop() {
  static String line;
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\r') continue;
    if (ch == '\n') { handle(line); line = ""; }
    else if (line.length() < 120) line += ch;
  }

  serviceChain();

  uint32_t now = millis();
  if (watch && stOk && now - lastWatch >= 500) {
    lastWatch = now;
    for (uint8_t k = 0; k < count; k++) printStatus(k);
    Serial.println();
  }
}
