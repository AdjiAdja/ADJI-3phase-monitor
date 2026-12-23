# Produksi dan perakitan, HW Rev B

## File untuk vendor

Kirim `hardware/fabrication/PM3-150-RevB-paket-produksi.zip`. Isinya Gerber 7 layer, 2 file bor, layout PDF skala 1:1, skematik, gambar 3D, dan catatan pesanan.

| Parameter | Nilai |
| --- | --- |
| Ukuran | 100 × 100 mm, 2 layer, sudut radius 3 mm |
| Bahan | FR-4 fiberglass 1,6 mm, tembaga 1 oz |
| Masking dan teks | Hitam, teks putih, dua sisi |
| Mirror | Tidak di-mirror. Semua layer dilihat dari sisi atas |
| Via | Tidak ditutup masking |

> [!WARNING]
> Jangan memakai bahan pertinax (FR-2). Papan ini membawa 220/380 V.

## Pemeriksaan papan kosong

1. Logo Arci Instruments dan ADJI terbaca normal di kedua sisi.
2. Cocokkan cetakan halaman 5 layout PDF (skala 100%) dengan komponen asli, terutama terminal 7,62 mm, rumah fuse, HLK-PM01, dan ESP32-C3.
3. Dengan multimeter, pastikan tidak ada sambungan antara sisi mains dan sisi 5 V, serta antara L1, L2, L3, dan N.
4. Jika lubang tidak berlapis tembaga, isi 37 via dengan kawat dan solder di kedua sisi.

## Urutan merakit

Dari komponen paling rendah ke paling tinggi:

1. Resistor R1, R3 sampai R7, dan dioda D1 sampai D5
2. Kapasitor keramik C3, C4, transistor Q1, LED D6 dan D7, tombol SW1
3. Header female U1 (2 × 8), J9, J10, J11, dan konektor JST J6 sampai J8
4. Elko C2 (perhatikan kutub), terminal J5
5. Sisi mains: varistor RV1 sampai RV3, NTC TH1, kapasitor X2 C1, rumah fuse F1 sampai F3, terminal J1 sampai J4
6. HLK-PM01 (PS1) paling akhir

Pasang ESP32-C3 di header, jangan disolder langsung, supaya bisa dilepas saat mengunggah firmware.

## Sebelum diberi tegangan

- Bersihkan sisa flux di sisi mains.
- Pastikan tidak ada kaki komponen yang terlalu panjang di sisi bawah. Potong maksimal 2 mm.
- Lanjutkan ke [prosedur pengujian](test-procedure.md).
