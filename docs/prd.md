# PRD dan Spesifikasi Teknis: Fieldline PM3-150

Arci Instruments Fieldline PM3-150, monitor listrik 3 fasa 150 A. Perangkat keras Rev B, firmware 0.1.1.

Diperbarui 20 Desember 2026

## Ringkasan

Alat ini memantau listrik 3 fasa sampai 150 A per fasa dengan satu ESP32-C3 SuperMini dan tiga PZEM-004T, lalu mengirim datanya lewat WiFi. PCB Rev B berukuran 100 × 100 mm sudah selesai didesain dan siap masuk tahap prototipe. Firmware 0.1.0 sudah bisa dikompilasi. Uji fisik belum dikerjakan.

Papan bisa diputar dan tiap komponennya bisa diklik di [model 3D interaktif](index.html).

![Tampilan 3D PCB Rev B](img/3d-mains.jpg)

Posisi komponen dan jalur di model ini berasal dari file KiCad. Bentuk komponennya ilustrasi, jadi jangan dipakai untuk mengukur kotak.

## Kebutuhan produk (PRD)

### Masalah dan pengguna

Panel 3 fasa 150 A perlu dipantau per fasa dari jarak jauh, termasuk saat salah satu fasa padam. PZEM-004T versi 100 A tidak bisa mengukur 150 A secara langsung.

Pengguna utama adalah petugas NOC dan data center yang memantau beban, serta teknisi yang memasang alat di panel. Profil pengguna ini masih asumsi dan perlu dikonfirmasi.

### Tujuan Rev B

1. Mengukur tegangan, arus, daya, energi, frekuensi, dan faktor daya di tiap fasa sampai 150 A.
2. Mengirim data ke dashboard lewat WiFi tanpa kabel data tambahan.
3. Tetap hidup dan melaporkan saat fasa L1 hilang, jika input AUX 5 V terpasang.
4. Memisahkan sisi 220/380 V dari sisi 5 V dengan jarak minimal 8 mm di PCB.

### Di luar lingkup Rev B

- Memutus atau mengendalikan beban
- Meter untuk transaksi atau tagihan resmi
- Proteksi arus lebih, kebocoran arus, atau fungsi keselamatan lain
- Analisis harmonisa dan bentuk gelombang

### Kebutuhan fungsional

| ID | Kebutuhan | Prioritas | Dianggap terpenuhi jika |
| --- | --- | --- | --- |
| F1 | Membaca 3 PZEM pada satu bus, alamat 1, 2, 3 | Wajib | Ketiga fasa terbaca tiap 2 detik selama 24 jam, gagal baca di bawah 1% |
| F2 | Mengalikan arus, daya, dan energi dengan faktor CT yang bisa diatur | Wajib | Faktor bawaan 10 dan tersimpan setelah listrik padam |
| F3 | Menghitung total daya dan energi 3 fasa | Wajib | Total sama dengan jumlah ketiga fasa |
| F4 | Mengirim data lewat MQTT | Wajib | Data tiap 10 detik, tersambung ulang otomatis setelah WiFi putus |
| F5 | Memberi peringatan fasa hilang, tegangan di luar batas, dan beban lebih | Wajib | Peringatan terkirim dalam 15 detik |
| F6 | Menjaga hitungan energi saat register PZEM kembali ke nol | Wajib | Total energi tidak pernah turun |
| F7 | Menampilkan nilai di OLED, ganti halaman dengan tombol | Sebaiknya | Halaman L1, L2, L3, dan total |
| F8 | Mengatur WiFi dan MQTT lewat halaman web lokal | Sebaiknya | Bisa diatur tanpa mengunggah ulang firmware |
| F9 | Menyediakan data lewat RS485 Modbus RTU | Nanti | Terbaca oleh satu master Modbus |
| F10 | Memperbarui firmware lewat jaringan | Nanti | Gagal pembaruan kembali ke versi lama |

### Kebutuhan nonfungsional

| ID | Kebutuhan | Target Rev B |
| --- | --- | --- |
| N1 | Akurasi arus total (CT dan PZEM) | ±2% pada beban 30 sampai 150 A, dibanding tang ampere terkalibrasi |
| N2 | Operasi terus-menerus | 7 hari tanpa restart |
| N3 | Keamanan akses | Password MQTT dan halaman web wajib diganti saat pemasangan |
| N4 | Kotak pelindung | Bahan plastik tahan api, tertutup, sisi mains tidak bisa tersentuh |

Angka target di kedua tabel adalah usulan awal dan belum diuji.

## Spesifikasi teknis

### Arsitektur

Arus 150 A tidak pernah melewati PCB. Papan hanya menerima tap tegangan lewat MCB 2 A, sedangkan arus dibaca lewat CT.

Diagram arsitektur ada di [README](../README.md#cara-kerja).

### Kelistrikan

| Parameter | Nilai |
| --- | --- |
| Sistem | 3 fasa 4 kawat, 220 V L-N / 380 V L-L, 50 Hz |
| Rentang tegangan per PZEM | 80 sampai 260 V AC, fasa ke netral |
| Arus beban maksimum | 150 A per fasa, kira-kira 99 kVA total pada 220 V |
| Proteksi di panel | MCB 3P+N 2 A |
| Proteksi di papan | Fuse T500 mA dan varistor 10D561K per fasa |
| Catu daya | HLK-PM01, 5 V 600 mA, diambil dari L1 |
| Catu daya cadangan | J5 AUX 5 V DC, digabung lewat dioda 1N5819 |
| Konsumsi 5 V | Perkiraan puncak 400 mA saat WiFi memancar, belum diukur |

### Rantai pengukuran arus

CT 200/5 A menurunkan arus 40 kali. Kabel sekundernya dililitkan 4 kali melewati CT bawaan PZEM, sehingga faktor kali akhirnya 10.

```latex
k = \frac{200/5}{4} = 10 \qquad I_{PZEM} = \frac{150\ \mathrm{A}}{10} = 15\ \mathrm{A}
```

| Besaran | Resolusi PZEM | Resolusi setelah ×10 |
| --- | --- | --- |
| Tegangan | 0,1 V | 0,1 V (tidak dikalikan) |
| Arus | 0,001 A | 0,01 A |
| Arus mulai terbaca | 0,02 A | 0,2 A |
| Daya | 0,1 W | 1 W |
| Energi | 1 Wh | 10 Wh |
| Batas hitung energi | 9.999,99 kWh | 99.999,9 kWh |

Pada beban penuh 33 kW per fasa, register energi kembali ke nol setelah sekitar 126 hari. Firmware harus menangani kejadian ini (F6).

### Pemakaian pin ESP32-C3 SuperMini

| Pin | Fungsi | Tujuan |
| --- | --- | --- |
| IO4 | UART1 TX | Bus RX PZEM lewat Q1 |
| IO3 | UART1 RX | Bus TX PZEM lewat D3, D4, D5 |
| IO6 | I2C SDA | OLED (J9) |
| IO7 | I2C SCL | OLED (J9) |
| IO5 | Input tombol | SW1, aktif rendah |
| IO10 | Output LED | D7 status |
| IO21 | UART0 TX | Modul RS485 (J10) |
| IO20 | UART0 RX | Modul RS485 (J10) |
| IO0, IO1 | Cadangan | J11 |
| IO2, IO8, IO9 | Tidak dipakai | Pin strapping saat boot |

### Konektor

| Ref | Fungsi | Urutan pin 1 sampai akhir |
| --- | --- | --- |
| J1 | Input mains | L1, L2, L3, N |
| J2, J3, J4 | Tegangan ke PZEM 1, 2, 3 | L setelah fuse, N |
| J5 | AUX 5 V | 5V, G |
| J6, J7, J8 | Data PZEM 1, 2, 3 | 5V, RX, TX, G |
| J9 | OLED I2C | 3V3, SCL, SDA, GND |
| J10 | Modul RS485 | 3V3, 5V, TX, RX, G |
| J11 | IO cadangan | 3V3, IO0, IO1, G |

### PCB

| Parameter | Nilai |
| --- | --- |
| Ukuran | 100 × 100 mm, sudut radius 3 mm |
| Lapisan | 2 layer, FR-4, tebal 1,6 mm |
| Tembaga | 1 oz (usulan) |
| Warna | Solder mask hitam, silkscreen putih (usulan) |
| Lebar jalur | Mains 1,5 mm, daya 0,6 mm, sinyal 0,35 mm |
| Clearance tembaga | Minimal 0,55 mm (terukur 0,552 mm) |
| Lubang bor dan via | Minimal 0,8 mm, pad via 1,6 mm |
| Jarak mains ke tegangan rendah | Minimal 8 mm |
| Jarak antarfasa | Minimal 4 mm |
| Jarak fasa ke netral | Minimal 2,5 mm |
| Lubang baut | 4 × M3 di sudut, 90 × 90 mm antar pusat |
| Perakitan | Semua komponen through-hole, satu sisi |


### Firmware

Firmware 0.1.1 memenuhi F1 sampai F8 di tingkat kode dan sudah berhasil dikompilasi, tetapi belum diuji di perangkat. F9 dan F10 belum dikerjakan. Format data lengkap ada di [mqtt.md](mqtt.md).

- **Komunikasi PZEM:** Modbus RTU 9600 8N1. Alamat diatur satu per satu sebelum ketiga modul digabung.
- **Topik MQTT:** `adji/power/<id-alat>/<l1|l2|l3|total>`, isi JSON.
- **Isi data:** `v`, `i`, `p`, `e`, `f`, `pf`, dan `ts`. Satuannya V, A, W, kWh, Hz, dan detik Unix.
- **Fasa hilang:** tiga kali gagal baca berturut-turut. PZEM ikut mati saat fasanya padam, jadi dari sisi ESP32 gejalanya sama dengan kabel data yang lepas. Firmware melaporkan keduanya sebagai satu alarm `lost`.
- **Batas peringatan awal:** tegangan di bawah 198 V atau di atas 242 V, arus di atas 135 A.

## BOM

Satu alat butuh 39 komponen di papan, ditambah modul dan bahan pemasangan di luar papan. Harga belum dicantumkan.

### A. Sisi mains dan catu daya

| Ref | Qty | Komponen | Spesifikasi | Ukuran footprint |
| --- | --- | --- | --- | --- |
| J1 | 1 | Terminal block 4 pin | 300 V atau lebih, 10 A | Pitch 7,62 mm |
| J2, J3, J4 | 3 | Terminal block 2 pin | 300 V atau lebih, 10 A | Pitch 7,62 mm |
| F1, F2, F3 | 3 | Rumah fuse PCB | Untuk fuse 5 × 20 mm | Pitch 22,6 mm |
| RV1, RV2, RV3 | 3 | Varistor 10D561K | 350 V AC, diameter 10 mm | Pitch 7,5 mm |
| TH1 | 1 | NTC 10D-9 | 10 Ω pada 25 °C | Pitch 7,5 mm |
| C1 | 1 | Kapasitor film X2 | 100 nF 275 V AC | Pitch 15 mm |
| PS1 | 1 | HLK-PM01 | 5 V 600 mA, terisolasi | Modul 34 × 20 mm |

### B. Pengendali dan semikonduktor

| Ref | Qty | Komponen | Spesifikasi | Ukuran footprint |
| --- | --- | --- | --- | --- |
| U1 | 1 | ESP32-C3 SuperMini | 2 × 8 pin | Jarak baris 15,24 mm |
| Q1 | 1 | Transistor 2N3904 | NPN, urutan kaki E-B-C | TO-92, pitch 2,54 mm |
| D1 sampai D5 | 5 | Dioda Schottky 1N5819 | 40 V 1 A | DO-41, pitch 10,16 mm |
| D6 | 1 | LED 3 mm hijau | Indikator daya | Pitch 2,54 mm |
| D7 | 1 | LED 3 mm merah | Indikator status | Pitch 2,54 mm |

### C. Komponen pasif

| Ref | Qty | Komponen | Spesifikasi | Ukuran footprint |
| --- | --- | --- | --- | --- |
| C2 | 1 | Elko | 470 µF 16 V | Diameter 10 mm, pitch 5 mm |
| C3, C4 | 2 | Kapasitor keramik | 100 nF 50 V | Pitch 5 mm |
| R1 | 1 | Resistor 4,7 kΩ | 1/4 W | Pitch 10,16 mm |
| R3 | 1 | Resistor 2,2 kΩ | 1/4 W | Pitch 10,16 mm |
| R4, R5 | 2 | Resistor 10 kΩ | 1/4 W | Pitch 10,16 mm |
| R6, R7 | 2 | Resistor 1 kΩ | 1/4 W | Pitch 10,16 mm |

Nomor R2 memang tidak dipakai.

### D. Konektor dan tombol tegangan rendah

| Ref | Qty | Komponen | Spesifikasi | Ukuran footprint |
| --- | --- | --- | --- | --- |
| J5 | 1 | Terminal block 2 pin | KF301 atau setara | Pitch 5,08 mm |
| J6, J7, J8 | 3 | JST XH 4 pin | Tegak, B4B-XH-A | Pitch 2,5 mm |
| J9, J11 | 2 | Header female 1 × 4 | Tegak | Pitch 2,54 mm |
| J10 | 1 | Header female 1 × 5 | Tegak | Pitch 2,54 mm |
| SW1 | 1 | Tactile switch 4 pin | 6 × 6 mm | 6,5 × 4,5 mm |

### E. Di luar papan

| Qty | Barang | Spesifikasi |
| --- | --- | --- |
| 1 | PCB Fieldline PM3-150 Rev B | 100 × 100 mm, 2 layer |
| 3 | PZEM-004T v3 100 A | Termasuk CT bawaan |
| 3 | CT 200/5 A | Kelas 0,5 atau 1, lubang sesuai kabel beban |
| 1 | MCB 3P+N 2 A | Kapasitas putus sesuai panel |
| 3 | Fuse 5 × 20 mm | T500 mA 250 V, keramik, siapkan cadangan |
| 3 | Kabel JST XH 4 pin | Ke PZEM |
| 2 | Header female 1 × 8 | Dudukan U1 |
| 4 | Spacer dan baut M3 nilon | Tinggi 10 mm |
| 1 | Kotak plastik | Tahan api, muat papan dan 3 PZEM |
| 1 | OLED I2C 0,96 inci | Opsional |
| 1 | Modul RS485 3,3 V | Opsional, arah otomatis |

## Pengujian, risiko, dan keputusan

### Urutan pengujian prototipe

Mains baru disambungkan setelah langkah 1 sampai 4 lulus. PZEM baru merespons saat sisi AC-nya bertegangan, jadi langkah 5 sudah memakai 220 V.

1. Cocokkan cetakan layout skala 1:1 dengan komponen asli.
2. Periksa papan kosong dengan multimeter: tidak ada hubungan antara sisi mains dan sisi 5 V.
3. Rakit sisi tegangan rendah dan beri 5 V lewat J5 dari catu daya dengan batas arus 500 mA.
4. Pastikan jalur 5 V dan 3,3 V benar, lalu uji ESP32, OLED, dan tombol.
5. Pasang di kotak tertutup dengan USB terlepas. Beri 220 V lewat MCB dan pengaman arus bocor, lalu atur alamat PZEM satu per satu.
6. Sambungkan ketiga PZEM ke satu fasa yang sama dan uji pembacaan bus bersama.
7. Uji tiga fasa di panel bersama teknisi listrik yang kompeten.
8. Bandingkan arus dengan tang ampere pada beban rendah, sedang, dan tinggi.
9. Jalankan 7 hari tanpa henti dan catat data yang hilang.

### Risiko utama

| Risiko | Dampak | Penanganan |
| --- | --- | --- |
| Sekunder CT terbuka saat ada beban | Tegangan tinggi, sengatan, CT rusak | Hubung singkat S1-S2 dulu sebelum melepas kabel, satu sisi dibumikan |
| USB terpasang saat mains aktif | Laptop atau orang terkena gangguan dari panel | Unggah firmware hanya saat mains dilepas |
| Footprint tidak cocok dengan komponen lokal | Papan tidak bisa dirakit | Cetak skala 1:1 sebelum pesan |
| Kotak logam melemahkan WiFi | Data terputus | Kotak plastik atau pasang alat di luar panel |
| Fasa L1 padam tanpa AUX 5 V | Alat mati dan tidak melapor | Pasang AUX 5 V dari UPS |
| Celah logo J dan I hanya 0,15 mm | Huruf tampak menyatu | Lebarkan khusus versi PCB |

### Status pengecekan desain

| Pemeriksaan | Hasil |
| --- | --- |
| Koneksi PCB dibanding skematik | Sama, 110 titik sambungan |
| Jalur belum tersambung | 0 |
| Pelanggaran jarak di DRC | 0, pada clearance 0,55 mm |
| ERC skematik | 0 error, 0 peringatan (KiCad 7) |
| Uji logika firmware di PC | 25 pemeriksaan lulus |
| Uji fisik dan kelistrikan | Belum dilakukan |

### Keputusan yang masih terbuka

- [ ] Apakah AUX 5 V wajib dipasang di setiap lokasi?
- [ ] MQTT broker dan dashboard mana yang dipakai?
- [ ] Apakah RS485 Modbus RTU masuk firmware 0.2?
- [ ] Berapa target biaya dan jumlah unit?
- [ ] Apakah produk akan dijual? Jika ya, kebutuhan sertifikasi perlu ditinjau lebih dulu.

## Sumber

- [ESPEasy P102](https://espeasy.readthedocs.io/en/latest/Plugin/P102.html): rentang, resolusi, dan akurasi PZEM-004T
- [ShillehTek PZEM-004T](https://shillehtek.com/blogs/shillehtek-product-manuals/pzem-004t-ac-energy-meter-current-transformer-manual): rentang tegangan dan antarmuka
- [IAMMETER, double CT](https://www.iammeter.com/docs/double-ct): metode CT bertingkat
- [Schneider Electric FA212311](https://www.se.com/cz/cs/faqs/FA212311): pengaruh jumlah lilitan pada rasio CT
- [Library KiCad ESP32-C3 SuperMini](https://github.com/gtsuid/ESP32-C3-SuperMini-KiCad): susunan pin
