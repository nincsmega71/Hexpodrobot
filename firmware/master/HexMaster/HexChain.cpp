#include "HexChain.h"

void HexChain::begin(HardwareSerial &ser, int rxPin, int txPin, uint32_t baud) {
  s = &ser;
  byteUs = 10000000UL / baud;
  s->setRxBufferSize(2048);
  s->begin(baud, SERIAL_8N1, rxPin, txPin);
}

void HexChain::send(const uint8_t *body, uint16_t n) {
  while (s->available()) s->read();
  uint8_t sum = 0;
  for (uint16_t i = 0; i < n; i++) sum += body[i];
  uint8_t a5 = 0xA5, chk = uint8_t(~sum);
  s->write(&a5, 1);
  s->write(body, n);
  s->write(&chk, 1);
}

bool HexChain::readByte(uint8_t &b, uint32_t deadlineUs) {
  while ((int32_t)(micros() - deadlineUs) < 0) {
    if (s->available()) { b = uint8_t(s->read()); return true; }
  }
  return false;
}

// A visszaérkező keret (A5 nélkül, CHK-val együtt) a buf-ba. A hosszt a típus alapján követi.
bool HexChain::readFrame(uint8_t *buf, uint16_t &len, uint16_t maxLen, uint32_t timeoutUs) {
  uint32_t dl = micros() + timeoutUs;
  uint8_t b;
  do { if (!readByte(b, dl)) return false; } while (b != 0xA5);
  len = 0;
  auto get = [&](uint8_t &v) -> bool {
    if (!readByte(v, dl) || len >= maxLen) return false;
    buf[len++] = v; return true;
  };
  uint8_t type; if (!get(type)) return false;
  uint16_t rest = 0;
  if (type == 0x01) {                       // MOVE: NC NS [NC*5] [NS*8]
    uint8_t nc, ns; if (!get(nc) || !get(ns)) return false;
    rest = uint16_t(nc) * 5 + uint16_t(ns) * 8;
  } else if (type == 0x03) {                // ENUM: COUNT
    rest = 1;
  } else if (type == 0x02) {                // REG: HOP OP ADDR LEN [data] RESP [ERR data]
    uint8_t hop, op, addr, l, resp;
    if (!get(hop) || !get(op) || !get(addr) || !get(l)) return false;
    for (uint16_t i = 0; i < (op == 1 ? l : 0); i++) { uint8_t x; if (!get(x)) return false; }
    if (!get(resp)) return false;
    rest = resp ? uint16_t(1 + (op == 0 ? l : 0)) : 0;
  } else return false;
  for (uint16_t i = 0; i < rest; i++) { uint8_t x; if (!get(x)) return false; }
  uint8_t chk; if (!get(chk)) return false;
  uint8_t sum = 0;
  for (uint16_t i = 0; i + 1 < len; i++) sum += buf[i];
  if (uint8_t(~sum) != chk) { badFrames++; return false; }
  return true;
}

uint8_t HexChain::enumerate() {
  uint8_t body[2] = { 0x03, 0 };
  send(body, 2);
  uint8_t r[8]; uint16_t n;
  if (!readFrame(r, n, sizeof(r), 20000) || r[0] != 0x03) return 0;
  return r[1];
}

bool HexChain::move(const ChainCmd *cmds, uint8_t n, ChainStatus *st, uint8_t &back) {
  static uint8_t body[3 + 5 * MAX_SERVOS];
  uint16_t k = 0;
  body[k++] = 0x01; body[k++] = n; body[k++] = 0;
  for (uint8_t i = 0; i < n; i++) {
    body[k++] = cmds[i].flags;
    body[k++] = uint8_t(cmds[i].pos_x10); body[k++] = uint8_t(uint16_t(cmds[i].pos_x10) >> 8);
    body[k++] = uint8_t(cmds[i].time_ms); body[k++] = uint8_t(cmds[i].time_ms >> 8);
  }
  send(body, k);
  static uint8_t r[4 + 8 * MAX_SERVOS + 8]; uint16_t len;
  uint32_t to = 3000 + byteUs * (k + 8 * MAX_SERVOS) * 2;
  back = 0;
  if (!readFrame(r, len, sizeof(r), to) || r[0] != 0x01) return false;
  uint8_t ns = r[2];
  const uint8_t *p = r + 3 + r[1] * 5;       // a fel nem használt parancsok után
  for (uint8_t i = 0; i < ns && i < MAX_SERVOS; i++, p += 8) {
    st[i].pos_x10     = int16_t(p[0] | (p[1] << 8));
    st[i].current_ma  = int16_t(p[2] | (p[3] << 8));
    st[i].voltage_x10 = p[4];
    st[i].temp_c      = p[5];
    st[i].error       = p[6];
    st[i].info        = p[7];
  }
  back = ns;
  return true;
}

bool HexChain::regRead(uint8_t idx, uint8_t addr, uint8_t len, uint8_t *out, uint8_t *err) {
  uint8_t body[6] = { 0x02, idx, 0, addr, len, 0 };
  send(body, 6);
  uint8_t r[48]; uint16_t n;
  if (!readFrame(r, n, sizeof(r), 20000) || r[0] != 0x02 || r[1] != 0xFF || r[5] != 1) return false;
  if (err) *err = r[6];
  memcpy(out, r + 7, len);
  return r[6] == 0;
}

bool HexChain::regWrite(uint8_t idx, uint8_t addr, const uint8_t *data, uint8_t len, uint8_t *err) {
  uint8_t body[6 + 32];
  uint8_t k = 0;
  body[k++] = 0x02; body[k++] = idx; body[k++] = 1; body[k++] = addr; body[k++] = len;
  memcpy(body + k, data, len); k += len;
  body[k++] = 0;
  send(body, k);
  uint8_t r[48]; uint16_t n;
  if (!readFrame(r, n, sizeof(r), 20000) || r[0] != 0x02 || r[1] != 0xFF) return false;
  uint8_t e = r[5 + len + 1];
  if (err) *err = e;
  return e == 0;
}

bool HexChain::regWriteAll(uint8_t addr, const uint8_t *data, uint8_t len) {
  uint8_t body[6 + 32];
  uint8_t k = 0;
  body[k++] = 0x02; body[k++] = 0xFE; body[k++] = 1; body[k++] = addr; body[k++] = len;
  memcpy(body + k, data, len); k += len;
  body[k++] = 0;
  send(body, k);
  uint8_t r[48]; uint16_t n;
  return readFrame(r, n, sizeof(r), 20000);
}

bool HexChain::read16(uint8_t idx, uint8_t addr, int16_t &v) {
  uint8_t d[2];
  if (!regRead(idx, addr, 2, d)) return false;
  v = int16_t(d[0] | (d[1] << 8));
  return true;
}
