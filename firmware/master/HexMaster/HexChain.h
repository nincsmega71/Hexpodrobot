/*
 * HexChain – a lánc-szervók kezelése ESP32-S3-ról
 * Bekötés: TX -> az első modul DATA BE ere, RX <- a lánc visszatérő ere (3. ér).
 * Az utolsó modul KI csatlakozóján lezáró köti össze a DATA KI-t és a visszatérő eret.
 * Protokoll: docs/lanc-protokoll.md
 */
#pragma once
#include <Arduino.h>

namespace Reg {
  constexpr uint8_t MODEL = 0x00, FW_VERSION = 0x02, CHAIN_INDEX = 0x05, BAUD = 0x06,
                    MIN_ANGLE = 0x08, MAX_ANGLE = 0x0A, POT_ZERO = 0x0C, DIRECTION = 0x0E,
                    PULSE_CENTER = 0x10, PULSE_SPAN = 0x12, PWM_FREQ = 0x14, POT_REF = 0x16,
                    CURRENT_LIMIT = 0x18, STALL_TIME = 0x1A, WATCHDOG = 0x1B, POT_SCALE = 0x1C,
                    TORQUE = 0x28, LED = 0x29, GOAL_POS = 0x2A, MOVE_TIME = 0x2C, MAX_SPEED = 0x2E,
                    PULSE_OUT = 0x30, POT_RAW = 0x32,
                    PRESENT_POS = 0x38, PRESENT_SPEED = 0x3A, PRESENT_CURRENT = 0x3C,
                    VOLTAGE = 0x3E, TEMPERATURE = 0x3F, ERROR = 0x40, MOVING = 0x41,
                    EEPROM_END = 0x28;
}

constexpr uint8_t MF_TORQUE = 0x01, MF_IDENTIFY = 0x02, MF_CLEAR_ERR = 0x04;
constexpr uint8_t SI_MOVING = 0x01, SI_TORQUE = 0x02, SI_PREV_BAD = 0x04, SI_WARN = 0x08, SI_NO_CMD = 0x10;
constexpr uint8_t MAX_SERVOS = 48;

struct ChainCmd {
  uint8_t  flags = 0;        // MF_*
  int16_t  pos_x10 = 0;      // 0,1 fok
  uint16_t time_ms = 0;      // mozgásidő, 0 = max. sebesség
};

struct ChainStatus {
  int16_t pos_x10;
  int16_t current_ma;
  uint8_t voltage_x10;
  uint8_t temp_c;
  uint8_t error;             // hibabitek (docs/lanc-protokoll.md)
  uint8_t info;              // SI_*
};

class HexChain {
public:
  void begin(HardwareSerial &ser, int rxPin, int txPin, uint32_t baud = 1000000);

  // A lánc hossza (0 = nincs válasz). Közben minden modul megtudja a helyét.
  uint8_t enumerate();

  // Parancs mindenkinek, állapot mindenkitől. n = parancsok száma, back = a visszaérkezett állapotok száma.
  bool move(const ChainCmd *cmds, uint8_t n, ChainStatus *st, uint8_t &back);

  // Regiszter-elérés a lánc 'idx'-edik modulján (0 = első)
  bool regRead(uint8_t idx, uint8_t addr, uint8_t len, uint8_t *out, uint8_t *err = nullptr);
  bool regWrite(uint8_t idx, uint8_t addr, const uint8_t *data, uint8_t len, uint8_t *err = nullptr);
  bool regWriteAll(uint8_t addr, const uint8_t *data, uint8_t len);
  bool read16(uint8_t idx, uint8_t addr, int16_t &v);
  bool write8(uint8_t idx, uint8_t addr, uint8_t v)  { return regWrite(idx, addr, &v, 1); }
  bool write16(uint8_t idx, uint8_t addr, int16_t v) {
    uint8_t d[2] = { uint8_t(v), uint8_t(uint16_t(v) >> 8) }; return regWrite(idx, addr, d, 2);
  }

  uint8_t lastBadFrames() const { return badFrames; }

private:
  HardwareSerial *s = nullptr;
  uint32_t byteUs = 10;
  uint8_t badFrames = 0;
  void send(const uint8_t *body, uint16_t n);                 // A5 + body + CHK
  bool readByte(uint8_t &b, uint32_t deadlineUs);
  bool readFrame(uint8_t *buf, uint16_t &len, uint16_t maxLen, uint32_t timeoutUs);
};
