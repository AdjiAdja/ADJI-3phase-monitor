// Frame Modbus RTU untuk PZEM-004T v3. Tanpa ketergantungan Arduino agar bisa diuji di PC.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace pzem {

constexpr uint8_t ADDR_ANY = 0xF8;  // dijawab modul mana pun, hanya aman untuk 1 modul di bus
constexpr size_t REQ_LEN = 8;
constexpr size_t READ_RESP_LEN = 25;

struct Reading {
  float v = 0, i = 0, p = 0, f = 0, pf = 0;  // nilai mentah modul, belum dikali faktor CT
  uint32_t e_wh = 0;
};

enum class Result : uint8_t { Ok, Timeout, BadLength, BadCrc, BadAddress, Exception };

inline uint16_t crc16(const uint8_t* d, size_t n) {
  uint16_t c = 0xFFFF;
  while (n--) {
    c ^= *d++;
    for (int k = 0; k < 8; k++) c = (c & 1) ? (c >> 1) ^ 0xA001 : c >> 1;
  }
  return c;
}

inline bool crcOk(const uint8_t* d, size_t n) {
  if (n < 4) return false;
  const uint16_t c = crc16(d, n - 2);
  return d[n - 2] == (c & 0xFF) && d[n - 1] == (c >> 8);
}

inline void request(uint8_t addr, uint8_t fn, uint16_t reg, uint16_t val, uint8_t out[REQ_LEN]) {
  out[0] = addr; out[1] = fn;
  out[2] = reg >> 8; out[3] = reg & 0xFF;
  out[4] = val >> 8; out[5] = val & 0xFF;
  const uint16_t c = crc16(out, 6);
  out[6] = c & 0xFF; out[7] = c >> 8;
}

inline void readRequest(uint8_t addr, uint8_t out[REQ_LEN]) { request(addr, 0x04, 0x0000, 10, out); }
inline void setAddressRequest(uint8_t target, uint8_t next, uint8_t out[REQ_LEN]) { request(target, 0x06, 0x0002, next, out); }

inline Result parseRead(uint8_t addr, const uint8_t* b, size_t n, Reading& r) {
  if (n == 0) return Result::Timeout;
  if (n >= 5 && (b[1] & 0x80) && crcOk(b, 5)) return Result::Exception;
  if (n != READ_RESP_LEN) return Result::BadLength;
  if (!crcOk(b, n)) return Result::BadCrc;
  if (b[0] != addr || b[1] != 0x04 || b[2] != 20) return Result::BadAddress;
  auto u16 = [&](int k) { return (uint32_t)((b[3 + 2 * k] << 8) | b[4 + 2 * k]); };
  auto u32 = [&](int k) { return u16(k) | (u16(k + 1) << 16); };  // word rendah lebih dulu
  r.v = u16(0) * 0.1f;
  r.i = u32(1) * 0.001f;
  r.p = u32(3) * 0.1f;
  r.e_wh = u32(5);
  r.f = u16(7) * 0.1f;
  r.pf = u16(8) * 0.01f;
  return Result::Ok;
}

}  // namespace pzem
