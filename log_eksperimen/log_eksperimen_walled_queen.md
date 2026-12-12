# Log Eksperimen Walled N-Queen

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

## Catatan versi final yang disubmit

V4 adalah versi yang diuji pada benchmark di atas dan pernah dipromosikan ke
solver aktif. Versi final yang disubmit kemudian menjadi V9:
`PunyaAle/walledQueen/walledQueenv9.cpp` identik byte-per-byte dengan
`Solver/fiks/walledQueen.cpp`. V9 menambahkan DFS iteratif, batas komponen
dinamis, dan tabel transposisi. Log ini belum memuat verifikasi maupun benchmark
khusus V9; seluruh angka V4 di atas tetap merupakan data historis V4 dan tidak
boleh dianggap sebagai hasil V9.
