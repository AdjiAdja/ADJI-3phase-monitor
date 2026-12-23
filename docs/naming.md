# Sistem penamaan produk

Semua perangkat keras memakai pola **Seri + kode fungsi + nomor**. Contoh: **Fieldline PM3-150** adalah seri Fieldline, fungsi pemantau daya (PM), 3 fasa, 150 A.

Merek Arci Instruments dan ADJI dicetak berdampingan di PCB sesuai lockup logo.

> [!NOTE]
> Hanya PM3-150 yang sudah dipakai di PCB. Nama lain di bawah adalah usulan untuk proyek lain dan belum diterapkan.

## Seri

| Seri | Untuk |
| --- | --- |
| Fieldline | Perangkat pemantau dan kontrol di panel listrik, shelter, dan data center |
| Agriline | Kontroler peternakan dan pertanian |
| Core | Board inti atau platform untuk produk lain |

## Kode fungsi

| Kode | Fungsi |
| --- | --- |
| PM | Pemantau daya listrik |
| RM | Pemantau rectifier |
| UM | Pemantau UPS |
| EC | Kontrol iklim dan pendingin ruangan |
| TH | Sensor suhu dan kelembapan |
| VS | Kamera dan pemantauan visual |
| AX | Kontrol akses pintu |

Angka pertama sesudah kode adalah generasi atau jumlah kanal. Angka sesudah tanda hubung adalah rating, bila ada.

## Nama untuk proyek perangkat keras

| Proyek | Nama produk | Status |
| --- | --- | --- |
| Monitor listrik 3 fasa 150 A | **Fieldline PM3-150** | Dipakai, HW Rev B |
| Monitoring dan kontrol AC split (ADJI Smart Cooling) | Fieldline EC1 | Usulan |
| Monitoring rectifier Huawei SM01 (RectiLink) | Fieldline RM1 | Usulan |
| Monitoring UPS Vertiv Liebert GXT RT+ | Fieldline UM1 | Usulan |
| Node suhu rack ESP8266 + DHT22 | Fieldline TH1 | Usulan |
| CCTV shelter ESP32-CAM (ADJI Smart CCTV) | Fieldline VS1 | Usulan |
| Smart door + UPS 12 V | Fieldline AX1 | Usulan |
| Kontroler peternakan Grizzly | Agriline G1 "Grizzly" | Usulan |
| Board IoT ARCI | Arci Core | Usulan |

## Revisi

| Penanda | Arti |
| --- | --- |
| HW Rev A, B, C | Revisi PCB. Huruf baru berarti file Gerber berbeda |
| FW 0.1.1 | Versi firmware |

Rev A1 adalah varian Rev A untuk vendor dengan aturan clearance 0,3 mm. Rev B menggantikannya.
