// Pin dan nilai bawaan. Nilai operasional diubah lewat halaman web, bukan di sini.
#pragma once
#include <stdint.h>

#define FW_VERSION "0.1.1"
#define PRODUCT "Fieldline PM3-150"

// Pin sesuai PCB Rev A
constexpr int PIN_PZEM_RX = 3;   // dari D3-D5 (wired-AND)
constexpr int PIN_PZEM_TX = 4;   // ke Q1 (level shift 5 V)
constexpr int PIN_SDA = 6;
constexpr int PIN_SCL = 7;
constexpr int PIN_BUTTON = 5;    // SW1, aktif rendah
constexpr int PIN_LED = 10;      // D7, aktif tinggi

constexpr uint32_t POLL_MS = 2000;
constexpr uint32_t PUBLISH_MS = 10000;
constexpr uint32_t PZEM_TIMEOUT_MS = 250;
constexpr uint32_t ENERGY_SAVE_MS = 10UL * 60 * 1000;
constexpr uint32_t SETUP_AP_MS = 10UL * 60 * 1000;
constexpr uint32_t HOLD_SETUP_MS = 5000;

constexpr uint8_t LOST_AFTER = 3;    // gagal baca berturut-turut
constexpr uint8_t ALARM_AFTER = 3;   // pembacaan berturut-turut di luar batas

constexpr float DEF_CT = 10.0f;      // (200/5) / 4 lilitan
constexpr float DEF_VMIN = 198.0f;
constexpr float DEF_VMAX = 242.0f;
constexpr float DEF_IMAX = 135.0f;
