# Log Eksperimen Walled N-Queen
Tanggal pengukuran terakhir: 2 Desember 2026.
## V4: segmentasi empat arah dan komponen independen

V4 memberi setiap sel bebas ID segmen horizontal, vertikal, diagonal utama,
dan diagonal anti-utama. Sel yang berbagi segmen digabung dengan union-find;
komponen yang tidak berbagi segmen dapat dicari terpisah karena tidak ada
serangan yang melintasi antarkomponen. Untuk setiap komponen, segmen horizontal
diurutkan dari jumlah sel terkecil (MRV). DFS bitmask 64-bit menyimpan pemakaian
segmen vertikal dan dua diagonal, dengan tiga word sebagai fallback untuk ID
segmen di atas 63.

Batas atas cabang dihitung dari jumlah segmen horizontal tersisa dan jumlah
segmen unik vertikal/diagonal yang belum dipakai. Satu lintasan mencari optimum
sambil menyimpan konfigurasi terbaik sementara; konfigurasi lama dihapus bila
ditemukan nilai yang lebih tinggi. Setelah tiap komponen selesai, hasil optimum
digabung sebagai produk Kartesian. Papan tanpa wall memakai fast path bitmask
Normal N-Queen dengan pemangkasan simetri refleksi.

## Verifikasi

V4 dibandingkan dengan solver aktif V2 dan semua papan keluarannya diperiksa
dengan `validCheck.cpp`; kumpulan hasil dinormalisasi untuk pemeriksaan
kesamaan dan duplikat. Sebanyak 82 konfigurasi berhasil diverifikasi untuk
N=4–12, mencakup papan kosong, satu wall di tengah, pemisah satu baris,
diagonal, checkerboard, wall acak sparse/dense, dan papan penuh wall. Papan
dengan pemisah vertikal/horizontal yang membentuk komponen diuji untuk N=4–8;
papan yang dipisah menjadi empat komponen diuji untuk seluruh N=4–12.
Semua papan yang diuji valid, unik, dan identik dengan V2.

Pengujian semua kemungkinan wall tidak dilakukan. Percobaan memproses papan
vertikal penuh wall pada N=11 menghasilkan jutaan papan optimal dan membuat
baseline pembanding berakhir dengan `std::bad_alloc`; pola semacam itu
didokumentasikan sebagai batas keluaran yang secara inheren memerlukan memori
besar, bukan sebagai kasus uji yang berhasil.

## Benchmark WASM 27 kasus

Suite simulasi berisi 27 papan: untuk setiap N=4–12, papan kosong, satu wall
pusat, dan dua pemisah penuh pada baris/kolom tengah (empat komponen).
Setiap pengukuran memakai instance WASM baru; satu run pertama menjadi
warm-up, dilanjutkan tujuh sampel. Hasil total menjumlahkan best per kasus dan
median per kasus. Heap adalah penjumlahan peak tiap kasus, diukur setelah
`nq_solve()` dan sebelum packing hasil. Build memakai Emscripten lokal 7.0.0,
`-O2`, C++17, harness tester, dan batas memori 512 MiB.

| Solver | Total best (ms) | Total median (ms) | Jumlah heap peak (byte) | Compile WASM (s) |
|---|---:|---:|---:|---:|
| V2 aktif sebelum promosi | 218,9516 | 230,6754 | 17.125.376 | 10,4675 |
| V4 | 85,0169 | 89,1142 | 17.948.672 | 6,6532 |

Dalam simulasi ini V4 memangkas total best sekitar 61,2% (2,58 kali lebih
cepat) dan mempercepat kasus empat komponen besar secara nyata. Namun, V4 lebih
lambat daripada V2 untuk papan kosong dan sebagian papan dengan satu wall.
Jumlah heap peak pada suite juga naik sekitar 4,8%, sementara compile lokal
6,65 s masih jauh dari sasaran 1,5–2,0 s. Karena itu angka simulasi bukan bukti
bahwa target leaderboard 5,06 ms telah tercapai.

Angka V1 1,46 s, V2 2,03 s, dan leaderboard 5,09 ms adalah pengukuran
sebelumnya yang disampaikan pengguna. Source V1 dengan signature harness dan
input 27 papan yang persis sama tidak tersedia untuk pengukuran head-to-head
yang dapat direproduksi; karena itu angka tersebut tidak dicampurkan dengan
hasil suite simulasi lokal di atas. Uji leaderboard langsung tetap diperlukan.

V4 dipromosikan ke `Solver/fiks/walledQueen.cpp` karena lulus seluruh uji
konfigurasi yang dijalankan dan jauh lebih cepat pada simulasi 27 kasus.
`npm run build:solvers -- --native` berhasil untuk kedua solver aktif.

## V9: verifikasi dan benchmark WASM

V9 adalah versi final yang disubmit. `PunyaAle/walledQueen/walledQueenv9.cpp`
identik byte-per-byte dengan `Solver/fiks/walledQueen.cpp`. Untuk papan tanpa
wall, V9 memakai fast path bitmask N-Queen dan simetri refleksi. Pada papan
ber-wall, V9 membentuk segmen serang empat arah dan komponen independen, lalu
mencari solusi tiap komponen dengan DFS iteratif, MRV, bound empat arah,
pemeriksaan bound komponen dinamis, dan tabel transposisi.

### Verifikasi hasil

V9 dibandingkan dengan V4 pada suite 27 papan, tiga jenis untuk setiap N=4–12:
papan kosong, satu wall di `(floor(N/2), floor(N/2))`, dan pemisah silang pada
indeks `floor(N/2)` (satu baris dan satu kolom penuh wall) yang membentuk empat
komponen. Untuk setiap papan, himpunan board keluaran V9 identik dengan V4.
Pemeriksa independen juga memastikan
setiap board V9 valid terhadap aturan serangan yang diputus wall dan tidak ada
board duplikat. Pada papan kosong, jumlah hasil cocok dengan jumlah solusi
Normal yang diketahui untuk semua N=4–12. Pengujian ini adalah sampel
terstruktur, bukan enumerasi seluruh konfigurasi wall; kesamaan dengan V4
memvalidasi terhadap baseline yang hasilnya telah diperiksa pada eksperimen
V4, bukan bukti formal untuk semua papan.

### Benchmark WASM head-to-head

Kedua solver dibangun dengan `npm run build:solvers -- --native`, Emscripten
7.0.0, `-O2`, dan C++17. Pengukuran dijalankan pada Node.js 24.13.0. Setiap
solver/papan menjalankan satu run validasi/warm-up lalu tujuh sampel timed
masing-masing dalam instance WASM baru. Timer hanya mengukur pemanggilan
`nq_solve()`; total best dan total median menjumlahkan hasil best dan median
per papan pada 27 kasus. Karena ini benchmark Node lokal, bukan leaderboard,
hasilnya tidak digabungkan dengan angka dari run atau mesin sebelumnya. Detail
CPU host tidak tercatat.

| Solver | Total best (ms) | Total median (ms) |
| --- | ---: | ---: |
| V4 | 91,1595 | 99,5615 |
| V9 | 51,6239 | 61,6515 |

Pada suite ini V9 memangkas total best sekitar 43,4% dan total median sekitar
38,1% dibanding V4. Namun V9 tidak menang pada setiap papan: untuk pola
pemisah silang N=11, best/median V9 adalah 2,2095/3,6117 ms, sedangkan V4
2,0075/2,2462 ms; pada N=12 nilainya 12,3232/16,6983 ms berbanding
9,6196/12,5657 ms. Jadi hasil agregat mendukung V9 pada suite tersebut, tetapi
belum membuktikan peningkatan universal atau pencapaian target leaderboard.

### Pengukuran memori N=12

Memori diukur dengan `MemoryProbe` yang sama dengan tester: dua run dengan pola
memori saling komplemen, pengukuran dilakukan setelah solver dan packing hasil.
Angka berikut adalah total byte tertulis (static + stack + heap) pada tiga
papan N=12; ini bukan jumlah heap peak suite 27 kasus.

| Papan N=12 | V4 total (byte) | V9 total (byte) | V4 heap (byte) | V9 heap (byte) |
| --- | ---: | ---: | ---: | ---: |
| Kosong | 1.592.612 | 1.592.512 | 1.590.948 | 1.590.948 |
| Satu wall tengah | 459.700 | 773.540 | 355.708 | 754.360 |
| Pemisah silang, empat komponen | 11.935.163 | 11.791.083 | 11.831.967 | 11.778.636 |

Kasus satu wall menunjukkan tambahan penggunaan memori V9; tabel transposisi
dapat dialokasikan setelah pencarian melewati 3.000 simpul. Pada papan
pemisah silang, penyimpanan 64.000 board optimum mendominasi penggunaan heap.
Pengukuran memori ini hanya mencakup tiga pola N=12, jadi tidak digunakan untuk
mengklaim peringkat Lightest atau total memori leaderboard.

V4 tetap merupakan tahap eksperimen terdahulu dan angka pada bagian V4 di atas
tetap historis. Benchmark V9 di bagian ini adalah pengukuran baru yang
terpisah; hasil V4 sebelumnya tidak boleh dilaporkan sebagai hasil V9.
