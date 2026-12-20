// Penghitung energi dan alarm. Tanpa ketergantungan Arduino agar bisa diuji di PC.
#pragma once
#include <stdint.h>

// Register energi PZEM berhenti di 9.999,99 kWh lalu kembali ke nol.
constexpr uint32_t PZEM_ENERGY_MOD = 10000000UL;  // Wh

struct EnergyCounter {
  double kwh = 0;        // total terskala, tidak pernah turun
  uint32_t last_wh = 0;  // register PZEM terakhir
  uint32_t seen = 0;

  void update(uint32_t raw_wh, float ct) {
    uint32_t delta = 0;
    if (!seen) {
      delta = raw_wh;
      seen = 1;
    } else if (raw_wh >= last_wh) {
      delta = raw_wh - last_wh;
    } else if (last_wh > PZEM_ENERGY_MOD / 10 * 9 && raw_wh < PZEM_ENERGY_MOD / 10) {
      delta = (PZEM_ENERGY_MOD - last_wh) + raw_wh;  // register penuh
    } else {
      delta = raw_wh;  // register di-reset atau modul diganti
    }
    last_wh = raw_wh;
    kwh += delta * (double)ct / 1000.0;
  }
};

// Alarm baru aktif (atau padam) setelah kondisi bertahan `need` pembacaan.
struct Alarm {
  bool on = false;
  uint8_t n = 0;
  bool update(bool cond, uint8_t need) {
    if (cond == on) { n = 0; return false; }
    if (++n < need) return false;
    on = cond; n = 0;
    return true;
  }
};

enum AlarmBit : uint8_t { AL_LOST = 1, AL_LOW = 2, AL_HIGH = 4, AL_OVER = 8 };

struct Limits { float vmin, vmax, imax; };

struct PhaseAlarms {
  Alarm lost, low, high, over;

  void ok(float v, float i, const Limits& L, uint8_t need) {
    lost.on = false; lost.n = 0;
    // histeresis 2 V dan 3% agar alarm tidak bolak-balik di ambang
    low.update(low.on ? v < L.vmin + 2 : v < L.vmin, need);
    high.update(high.on ? v > L.vmax - 2 : v > L.vmax, need);
    over.update(over.on ? i > L.imax * 0.97f : i > L.imax, need);
  }
  void fail(uint8_t need) {
    if (lost.update(true, need)) low = high = over = Alarm();
  }
  uint8_t mask() const {
    return (lost.on ? AL_LOST : 0) | (low.on ? AL_LOW : 0) | (high.on ? AL_HIGH : 0) | (over.on ? AL_OVER : 0);
  }
};
