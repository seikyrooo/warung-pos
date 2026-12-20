# MiniPOS Warung Sejahtera

Kasir sederhana di terminal, ditulis dalam C: katalog, pencarian, keranjang, struk, laporan penjualan, dan menu admin. Semua data ada di memori, jadi katalog dan laporan kembali ke awal setiap program ditutup.

```sh
docker build -t warung-pos .
docker run --rm -it --init warung-pos
```

`--init` diperlukan supaya Ctrl+C bisa menutup program di dalam container.

Tanpa Docker:

```sh
gcc -std=c11 -o warung-pos main.c
./warung-pos
```
