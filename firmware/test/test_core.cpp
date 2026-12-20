// Uji logika di PC:  g++ -std=c++17 -Wall -Ilib/adji_core/src test/test_core.cpp -o /tmp/t && /tmp/t
#include <cmath>
#include <cstdio>
#include <cstring>
#include "meter_logic.h"
#include "pzem_frame.h"

static int fails = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("GAGAL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
static bool near(double a, double b, double t = 1e-3) { return std::fabs(a - b) < t; }

static void frame(uint8_t addr, uint16_t v, uint32_t i, uint32_t p, uint32_t e, uint16_t f, uint16_t pf, uint8_t* b) {
  uint16_t w[10] = {v, (uint16_t)i, (uint16_t)(i >> 16), (uint16_t)p, (uint16_t)(p >> 16), (uint16_t)e, (uint16_t)(e >> 16), f, pf, 0};
  b[0] = addr; b[1] = 4; b[2] = 20;
  for (int k = 0; k < 10; k++) { b[3 + 2 * k] = w[k] >> 8; b[4 + 2 * k] = w[k] & 0xFF; }
  uint16_t c = pzem::crc16(b, 23); b[23] = c & 0xFF; b[24] = c >> 8;
}

int main() {
  using namespace pzem;
  uint8_t q[8];
  readRequest(1, q);
  const uint8_t want[8] = {0x01, 0x04, 0x00, 0x00, 0x00, 0x0A, 0x70, 0x0D};  // vektor Modbus standar
  CHECK(!memcmp(q, want, 8));
  setAddressRequest(ADDR_ANY, 2, q);
  CHECK(q[0] == 0xF8 && q[1] == 6 && q[3] == 2 && q[5] == 2 && crcOk(q, 8));

  uint8_t b[25]; Reading r;
  frame(2, 2203, 70000, 32991, 9876543, 500, 98, b);  // 70 A menguji word tinggi
  CHECK(parseRead(2, b, 25, r) == Result::Ok);
  CHECK(near(r.v, 220.3) && near(r.i, 70.0) && near(r.p, 3299.1, .01) && r.e_wh == 9876543 && near(r.f, 50) && near(r.pf, .98));
  CHECK(parseRead(1, b, 25, r) == Result::BadAddress);
  CHECK(parseRead(2, b, 24, r) == Result::BadLength);
  CHECK(parseRead(2, b, 0, r) == Result::Timeout);
  b[7] ^= 1; CHECK(parseRead(2, b, 25, r) == Result::BadCrc);
  uint8_t ex[5] = {2, 0x84, 2}; uint16_t c = crc16(ex, 3); ex[3] = c & 0xFF; ex[4] = c >> 8;
  CHECK(parseRead(2, ex, 5, r) == Result::Exception);

  EnergyCounter e;
  e.update(1000, 10); CHECK(near(e.kwh, 10));
  e.update(1000, 10); CHECK(near(e.kwh, 10));
  e.update(1500, 10); CHECK(near(e.kwh, 15));
  e.last_wh = 9999900; double k = e.kwh;
  e.update(50, 10); CHECK(near(e.kwh - k, 1.5));       // register penuh
  e.last_wh = 5000000; k = e.kwh;
  e.update(20, 10); CHECK(near(e.kwh - k, .2));        // register di-reset
  double prev = 0; EnergyCounter m; uint32_t raw = 9990000; bool mono = true;
  for (int s = 0; s < 100000; s++) { raw = (raw + 37) % PZEM_ENERGY_MOD; m.update(raw, 10); mono &= m.kwh >= prev; prev = m.kwh; }
  CHECK(mono);
  CHECK(near(m.kwh, (9990037 + 37.0 * 99999) * 10 / 1000, .01));
  k = m.kwh; m.update(raw + 10, 20); CHECK(near(m.kwh - k, .2));  // ganti faktor CT tidak mengubah riwayat

  PhaseAlarms a; Limits L{198, 242, 135};
  a.fail(3); a.fail(3); CHECK(a.mask() == 0); a.fail(3); CHECK(a.mask() == AL_LOST);
  a.ok(220, 50, L, 3); CHECK(a.mask() == 0);
  a.fail(3); a.fail(3); a.ok(220, 50, L, 3); a.fail(3); CHECK(a.mask() == 0);  // gagal sesekali bukan fasa hilang
  for (int s = 0; s < 3; s++) a.ok(190, 50, L, 3);
  CHECK(a.mask() == AL_LOW);
  for (int s = 0; s < 9; s++) a.ok(199, 50, L, 3);
  CHECK(a.mask() == AL_LOW);                            // masih di dalam histeresis
  for (int s = 0; s < 3; s++) a.ok(205, 140, L, 3);
  CHECK(a.mask() == AL_OVER);
  for (int s = 0; s < 3; s++) a.ok(250, 100, L, 3);
  CHECK(a.mask() == AL_HIGH);

  printf("%d pemeriksaan, %d gagal\n", checks, fails);
  return fails ? 1 : 0;
}
