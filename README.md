<p align="center"><img src="docs/img/banner.png" alt="ADJI 3-Phase Power Monitor 150 A" width="100%"></p>

<p align="center">
  <a href="../../actions/workflows/ci.yml"><img src="../../actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  <img src="https://img.shields.io/badge/MCU-ESP32--C3-0c0c0c" alt="ESP32-C3">
  <img src="https://img.shields.io/badge/PCB-KiCad%20%7C%20100%C3%97100%20mm-0c0c0c" alt="KiCad, 100 x 100 mm">
  <img src="https://img.shields.io/badge/Data-MQTT-0c0c0c" alt="MQTT">
  <img src="https://img.shields.io/badge/status-prototipe-b3261e" alt="Status: prototipe">
</p>

<p align="center"><b>Bahasa Indonesia</b> · <a href="README.en.md">English</a></p>

Monitor listrik 3 fasa 220/380 V sampai **150 A per fasa**, dari skematik dan PCB sampai firmware. Satu ESP32-C3 membaca tiga PZEM-004T, menampilkan datanya di OLED dan halaman web, lalu mengirimnya lewat MQTT.

<p align="center"><img src="docs/img/board-3d.gif" alt="PCB Rev A berputar" width="720"></p>

> [!CAUTION]
> Proyek ini bekerja dengan tegangan 220/380 V. Rev A adalah prototipe yang **belum diuji secara fisik** dan bukan alat proteksi atau meter tagihan. Baca [panduan pemasangan](docs/setup.md) sebelum merakit.

## Fitur

- **Per fasa dan total:** tegangan, arus, daya, energi, frekuensi, dan faktor daya.
- **Alarm:** fasa hilang, tegangan di luar batas, dan beban lebih, dikirim setelah sekitar 6 detik.
- **Energi tidak pernah mundur:** hitungan tetap benar saat register PZEM penuh atau listrik padam.
- **Atur dari browser:** WiFi, MQTT, faktor CT, batas alarm, dan alamat PZEM, tanpa unggah ulang firmware.
- **Password unik per alat:** tidak ada password bawaan.
- **Isolasi di PCB:** minimal 8 mm antara sisi mains dan sisi 5 V.

<p align="center"><img src="docs/img/web-ui.png" alt="Halaman web alat dengan data contoh" width="760"><br><sub>Halaman web alat, dengan data contoh</sub></p>

## Cara kerja

PZEM-004T hanya mampu 100 A. Karena itu arus diturunkan dua kali: CT 200/5 A membaginya 40, lalu 4 lilitan lewat CT bawaan PZEM membuat faktor akhirnya 10. Beban 150 A terbaca 15 A, dan arus besar tidak pernah melewati PCB.

```mermaid
flowchart LR
  P["Panel 3 fasa<br>220/380 V, 150 A"] -->|arus| CT["3× CT 200/5 A<br>4 lilitan"] --> Z["3× PZEM-004T<br>alamat 1, 2, 3"]
  P -->|MCB 2 A| F
  subgraph PCB["PCB Rev A"]
    F["Fuse + varistor"] --> S["HLK-PM01<br>5 V"] --> E["ESP32-C3"]
    I["Antarmuka bus<br>3,3 V ↔ 5 V"] <--> E
  end
  F -->|tegangan L-N| Z
  Z <-->|Modbus 9600| I
  U["AUX 5 V<br>dari UPS"] -.-> E
  E -->|WiFi| M["MQTT"]
  E --> O["OLED dan web"]
```

## Mulai cepat

```bash
cd firmware
pip install platformio
pio run -t upload
```

Sambungkan HP ke WiFi `ADJI-<id-alat>` (password tampil di OLED), lalu buka `http://192.168.4.1`. Langkah lengkapnya ada di [docs/setup.md](docs/setup.md).

## Isi repository

| Folder | Isi |
| --- | --- |
| [`hardware/kicad`](hardware/kicad) | Project KiCad 7 atau lebih baru |
| [`hardware/fabrication`](hardware/fabrication) | Gerber siap kirim ke pabrik |
| [`hardware/schematic-rev-a.pdf`](hardware/schematic-rev-a.pdf) | Skematik |
| [`hardware/bom.csv`](hardware/bom.csv) | Daftar komponen |
| [`firmware`](firmware) | Firmware PlatformIO dan uji logikanya |
| [`docs`](docs) | [Pemasangan](docs/setup.md), [format MQTT](docs/mqtt.md), [PRD dan spesifikasi](docs/prd.md), model 3D interaktif |

## Status

- [x] Skematik, ERC 0 error
- [x] PCB 2 layer, 0 pelanggaran jarak di DRC
- [x] Firmware 0.1.0 terkompilasi, 25 uji logika lulus
- [ ] Rakit dan uji sisi 5 V
- [ ] Uji di 220/380 V dan kalibrasi arus
- [ ] Dashboard Grafana
- [ ] RS485 Modbus RTU, pembaruan firmware lewat jaringan, MQTT dengan TLS

<p align="center"><img src="docs/img/3d-mains.jpg" alt="Sisi terminal mains" width="49%"> <img src="docs/img/3d-esp32.jpg" alt="Sisi ESP32-C3" width="49%"></p>

Bentuk komponen di gambar 3D adalah ilustrasi. Posisi komponen, jalur, dan ukuran papan berasal dari file KiCad.

## Lisensi

Firmware memakai [MIT](firmware/LICENSE). Desain perangkat keras dan dokumentasi memakai [CERN-OHL-P-2.0](hardware/LICENSE). Nama dan logo ADJI tidak termasuk, lihat [LICENSE.md](LICENSE.md).
