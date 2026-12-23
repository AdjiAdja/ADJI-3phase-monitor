# Panduan pemasangan Fieldline PM3-150

> [!CAUTION]
> Panel 220/380 V bisa mematikan. Pekerjaan di panel harus dilakukan atau diawasi teknisi listrik yang kompeten, dengan sumber listrik dimatikan dan dikunci. HW Rev B adalah prototipe yang belum diuji secara fisik.

## 1. Unggah firmware

Lepaskan semua sambungan mains, lalu sambungkan USB-C ke laptop.

```bash
cd firmware
pip install platformio
pio run -t upload
pio device monitor
```

Jika board tidak terdeteksi, tahan tombol BOOT, tekan RESET sekali, lalu lepaskan BOOT dan ulangi. Setelah selesai, **lepaskan USB**. Jangan pernah memasang USB saat J1 bertegangan.

## 2. Uji sisi tegangan rendah

Beri 5 V lewat J5 dari catu daya dengan batas arus 500 mA. Tanpa WiFi tersimpan, alat masuk mode setup:

1. Sambungkan HP ke WiFi `ADJI-<id-alat>`. Password-nya tampil di OLED dan Serial Monitor.
2. Buka `http://192.168.4.1`, masuk dengan user `admin` dan password yang sama.
3. Isi WiFi, broker MQTT, dan faktor CT, lalu simpan.

Password dibuat acak untuk tiap alat. Mode setup bisa dibuka lagi dengan menahan tombol MENU selama 5 detik.

## 3. Atur alamat PZEM

PZEM baru menjawab saat sisi AC-nya bertegangan. Lakukan langkah ini di kotak tertutup, USB terlepas, lewat MCB dan pengaman arus bocor.

1. Matikan listrik, lalu sambungkan **satu** PZEM saja.
2. Nyalakan, buka halaman web, pilih alamat 1, tekan **Atur alamat**.
3. Matikan, ganti PZEM berikutnya, ulangi untuk alamat 2 dan 3.

## 4. Pasang CT

- Pasang satu CT 200/5 A di kabel tiap fasa.
- Lilitkan kabel sekundernya **4 kali** melewati CT bawaan PZEM, lalu sambungkan S1 dan S2 menjadi rangkaian tertutup. Faktor CT menjadi 200 / 5 / 4 = 10.
- Bumikan satu sisi sekunder.
- Hubung singkat S1 dan S2 sebelum melepas kabel sekunder. Sekunder yang terbuka saat ada beban bisa menghasilkan tegangan berbahaya.

Tegangan dan CT tiap PZEM harus dari fasa yang sama: PZEM 1 dengan L1, PZEM 2 dengan L2, PZEM 3 dengan L3. Jika tertukar, arus tetap terbaca benar tetapi daya dan faktor dayanya salah.

## 5. Kalibrasi

Bandingkan arus dengan tang ampere pada beban rendah, sedang, dan tinggi. Sesuaikan faktor CT di halaman web jika selisihnya konsisten.

## Arti LED status

| LED | Arti |
| --- | --- |
| Menyala terus | Normal, MQTT tersambung |
| Kedip lambat | MQTT belum tersambung |
| Kedip cepat | Ada alarm |

## Keamanan jaringan

Halaman web memakai HTTP dan MQTT belum memakai TLS. Taruh alat di VLAN perangkat IoT dan jangan buka portnya ke internet.
