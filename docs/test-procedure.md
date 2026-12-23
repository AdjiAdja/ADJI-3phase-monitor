# Prosedur pengujian, HW Rev B

Isi kolom Hasil untuk setiap unit. Lanjut ke tahap berikutnya hanya jika semua langkah di tahap sebelumnya lulus.

> [!CAUTION]
> Tahap 3 dan 4 memakai 220/380 V. Kerjakan bersama teknisi listrik yang kompeten, lewat MCB dan pengaman arus bocor, dengan papan di dalam kotak tertutup dan USB terlepas.

Nomor unit: ________  Tanggal: ________  Penguji: ________

## Tahap 1. Papan kosong dan rakitan, tanpa tegangan

| No | Langkah | Kriteria lulus | Hasil |
| --- | --- | --- | --- |
| 1.1 | Ukur resistansi L2 dan L3 ke N di J1, PZEM belum tersambung | Lebih dari 1 MΩ. L1 ke N boleh lebih rendah karena ada HLK-PM01 | |
| 1.1b | Ukur resistansi antar L1, L2, L3 | Lebih dari 1 MΩ | |
| 1.2 | Ukur resistansi tiap fasa ke GND sisi 5 V | Tidak tersambung | |
| 1.3 | Ukur resistansi 5 V ke GND | Lebih dari 100 Ω | |
| 1.4 | Periksa arah dioda, elko C2, dan LED | Sesuai tanda di silkscreen | |

## Tahap 2. Sisi 5 V lewat J5, tanpa mains

Gunakan catu daya 5 V dengan batas arus 500 mA.

| No | Langkah | Kriteria lulus | Hasil |
| --- | --- | --- | --- |
| 2.1 | Arus saat ESP32 belum terpasang | Kurang dari 20 mA | |
| 2.2 | Pasang ESP32, ukur 3V3 di J9 pin 1 | 3,2 sampai 3,4 V | |
| 2.3 | LED PWR | Menyala | |
| 2.4 | WiFi `ADJI-<id-alat>` muncul, halaman web terbuka | Bisa masuk dengan password di OLED | |
| 2.5 | Tekan tombol MENU | Halaman OLED berganti | |
| 2.6 | Halaman web tanpa PZEM | Ketiga fasa "Tidak merespons", LED kedip cepat | |

## Tahap 3. Satu fasa 220 V

| No | Langkah | Kriteria lulus | Hasil |
| --- | --- | --- | --- |
| 3.1 | Beri 220 V ke L1 dan N, tanpa J5 | LED PWR menyala, alat hidup dari HLK-PM01 | |
| 3.2 | Atur alamat PZEM satu per satu (1, 2, 3) | Halaman web: "Berhasil" | |
| 3.3 | Sambungkan ketiga PZEM ke L1 | Ketiganya terbaca, selisih tegangan kurang dari 2 V | |
| 3.4 | Data MQTT di broker | Topik l1, l2, l3, total masuk tiap 10 detik | |

## Tahap 4. Tiga fasa dan beban

| No | Langkah | Kriteria lulus | Hasil |
| --- | --- | --- | --- |
| 4.1 | Tegangan tiap fasa | Sama dengan multimeter, selisih kurang dari 1% | |
| 4.2 | Arus pada beban rendah, sedang, tinggi | Sama dengan tang ampere, selisih kurang dari 2% | |
| 4.3 | Matikan MCB fasa L2 | Alarm L2 `lost` dalam 15 detik | |
| 4.4 | Matikan L1 dengan J5 terpasang | Alat tetap hidup dan melapor | |
| 4.5 | Jalankan 7 hari | Tidak restart, data hilang kurang dari 1% | |

Faktor CT boleh dikoreksi di halaman web jika selisih arus konsisten. Catat nilai akhirnya: ________
