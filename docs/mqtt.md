# Data MQTT

Semua topik diawali `adji/power/<id-alat>/`.

| Topik | Retain | Kapan dikirim | Isi |
| --- | --- | --- | --- |
| `l1`, `l2`, `l3` | Tidak | Tiap 10 detik | Data satu fasa |
| `total` | Tidak | Tiap 10 detik | Jumlah fasa yang terbaca |
| `alarm/l1`, `alarm/l2`, `alarm/l3` | Ya | Saat status berubah dan saat tersambung ulang | Status alarm |
| `status` | Ya | Saat tersambung dan terputus | `online` atau `offline` |

## Data fasa

```json
{"v":221.4,"i":92.31,"p":19820,"e":1843.22,"f":50.0,"pf":0.97,"alarm":0,"ts":1797730542}
```

| Kunci | Arti | Satuan |
| --- | --- | --- |
| `v` | Tegangan fasa ke netral | V |
| `i` | Arus setelah dikali faktor CT | A |
| `p` | Daya aktif | W |
| `e` | Energi kumulatif | kWh |
| `f` | Frekuensi | Hz |
| `pf` | Faktor daya | |
| `alarm` | Jumlah bit: 1 tidak merespons, 2 tegangan rendah, 4 tegangan tinggi, 8 arus lebih | |
| `ts` | Waktu Unix, 0 jika jam belum sinkron | detik |

Saat fasa tidak merespons, `v`, `i`, `p`, `f`, dan `pf` bernilai `null`. Nilai `e` tetap dikirim.

## Total

```json
{"p":48980,"e":5645.07,"pf":0.97,"phases":2,"ts":1797730542}
```

`phases` adalah jumlah fasa yang terbaca. Jika nilainya di bawah 3, `p` bukan daya seluruh panel.

## Alarm

```json
{"lost":false,"low":false,"high":false,"over":true,"ts":1797730542}
```

Alarm aktif setelah tiga pembacaan berturut-turut, sekitar 6 detik. `lost` berarti PZEM tidak menjawab: fasanya padam atau kabel datanya lepas. Keduanya tidak bisa dibedakan karena PZEM ikut mati saat fasa padam.
