# Laporan aturan desain, HW Rev B

Diperiksa pada 23 Desember 2026 dengan KiCad 7. CI juga menjalankan ERC dan DRC dengan KiCad 9 di setiap push.

## Aturan vendor dan hasil

| Aturan | Batas | Rev B | Hasil |
| --- | --- | --- | --- |
| Lebar jalur | Min 0,3 mm, disarankan lebih | 0,35 mm sinyal, 0,6 mm 5 V, 1,5 mm mains | Lulus |
| Clearance | Min 0,5 mm, disarankan lebih | Aturan 0,55 mm, terkecil terukur 0,552 mm | Lulus |
| Lubang bor, termasuk via | Min 0,8 mm | Terkecil 0,8 mm, via 0,8/1,6 mm | Lulus |

## Aturan keselamatan

| Aturan | Nilai |
| --- | --- |
| Jarak tembaga 220/380 V ke tembaga 5 V | Min 8 mm, dicek dengan aturan DRC khusus |
| Jarak antarfasa | Min 4 mm |
| Jarak fasa ke netral | Min 2,5 mm |
| Zona pemisah | Tidak ada tembaga pada x = 50 sampai 59 mm |

Aturan 8 mm diuji dengan sengaja menaruh jalur GND 5 mm dari pad fuse. DRC menolaknya, jadi aturan ini benar-benar aktif.

## Hasil pemeriksaan

| Pemeriksaan | Hasil |
| --- | --- |
| ERC skematik | 0 error |
| Jalur belum tersambung | 0 |
| Pelanggaran clearance dan lebar | 0 |
| Koneksi PCB dibanding skematik | Sama, 110 titik sambungan |
| Kaki komponen yang disambung jalur sisi atas | 0 |
| Peringatan tersisa | Silkscreen bertumpuk atau terpotong masking, dan 1 pad GND (SW1) dengan satu spoke thermal |

## Papan untuk lubang tanpa lapisan tembaga

Semua kaki komponen tersambung di sisi bawah. Sisi atas hanya berisi jalur antar-via dan bidang GND. Papan tetap bisa dipakai jika vendor tidak melapisi lubang (non-PTH), asalkan 37 via disambung manual dengan kawat dan disolder di kedua sisi sebelum komponen dipasang.
