# Log Eksperimen Normal N-Queens

Tanggal pengukuran terakhir: 2 Desember 2026.

## Ruang Lingkup dan Metode

Seluruh solver diuji pada papan kosong untuk `N = 4..12`, menggunakan Emscripten WASM dengan `-O2`, C++17, `--profiling-funcs`, dan harness `Tester/Harness/nqueen_runtime.cpp`. Setiap ukuran mendapat satu warm-up dan delapan pengukuran pada modul WASM baru; setiap versi dijalankan dalam proses Node terpisah. GC dipaksa sebelum interval timing, bukan di dalamnya. `best` adalah waktu minimum, `median` adalah median delapan sampel. Heap delta dibaca dari `nq_heap_top()` setelah solver selesai dan sebelum hasil di-pack. Build lokal menggunakan emcc 7.0.0 dan Node.js v24.13.0.

Keluaran setiap versi diverifikasi menggunakan `verifyAllNQueensSolutions` dan dibandingkan sebagai himpunan solusi, bukan hanya jumlah. Seluruh versi yang tercantum menghasilkan solusi valid, unik, dan jumlah yang tepat.

## Evolusi Solver

| Versi | Pendekatan | Catatan |
|---|---|---|
| V4 | Backtracking rekursif, bitmask kolom/diagonal, simetri cermin kolom pada baris pertama | Mengurangi setengah pencarian akar; rekursi dan produksi semua solusi tetap diperlukan. |
| V5 | DFS iteratif, stack mask, simetri 2-fold, unrolling dua baris terakhir | Menghilangkan pemanggilan rekursif pada pencarian; struktur keluaran tetap `vector<vector<int>>`. |
| V6 | Baseline DFS iteratif LSB, simetri 2-fold, unrolling dua baris terakhir | Mengambil bit valid terendah terlebih dahulu; baseline untuk mengisolasi dampak urutan kandidat. |
| Knight | Sama dengan V6, tetapi mencoba kolom berjarak dua dari ratu sebelumnya lebih dahulu | Value ordering saja: tidak membuang kandidat valid dan tidak mengurangi seluruh pohon enumerasi. |
| V7 | DFS iteratif, pemeriksaan prefix kanonik D4 dan ekspansi orbit simetri unik | Memangkas prefix yang sudah terbukti nonkanonik, lalu menghasilkan transformasi unik di leaf. Tidak membatasi ratu ke tepi; pembatasan seperti itu akan membuang solusi. |
| V8 | DFS rekursif bitmask, fungsi mirror/single terpisah, array posisi `int`, unrolling dua baris terakhir | Menghilangkan flag mirror dan loop konversi di leaf; tetap memakai seluruh solusi 2-fold V4. |
| V9 (Used1D) | DFS rekursif dengan array `used` untuk kolom dan dua diagonal; fungsi mirror/single terpisah; output dialokasikan sesuai jumlah solusi | Mengganti pemeriksaan mask bit dengan tiga indeks dan akses array per kandidat. Indeks diagonal naik memakai offset `3N-1`, sehingga seluruh indeks berada dalam rentang `0..5N-3` pada array `5N-2`. |
| V10 | DFS rekursif `template<int N>` berbasis bitmask, two-fold symmetry breaking, pencerminan dibuat di leaf | Mengkhususkan ukuran papan saat compile-time dan menghapus `n`, `full`, serta flag mirror dari parameter rekursi. |
| V11 | V10 dengan unrolling eksplisit dua baris terakhir dan output vector berukuran tetap | Mengisi slot hasil yang sudah dialokasikan menggunakan pointer `data()`; inner `vector<int>` tetap memerlukan buffer masing-masing solusi. |
| V12 | Rekursi `template<int N, int Row>` dengan mask dan kedalaman compile-time | Mengganti parameter row runtime dengan instansiasi rekursi terpisah untuk setiap baris; membangun pasangan cermin di base case `if constexpr`. |
| V13 | V12 dengan unrolling dua baris terakhir dan cermin ditulis langsung ke vector hasil | Menghindari dua tahap cermin melalui array sementara; evaluasi berpasangan menunjukkan keunggulan runtime kecil yang tidak konsisten antar-run. |
| V14 | Prefix canonical D4, ekspansi orbit unik, dan output melalui `pushBoard` ke slot matriks hasil | Memotong cabang yang sudah pasti nonkanonik dan membentuk semua orientasi; pemeriksaan transformasi di banyak node jauh lebih mahal daripada penghematan runtime pada pengukuran ini. |
| V15 | DFS iteratif `template<int N>` dengan stack mask lokal berukuran tetap dan simetri refleksi 2-fold | Menghapus pemanggilan rekursif, mempertahankan bitmask konflik, dan memangkas dead-end sebelum naik ke baris berikutnya. |

## Benchmark WASM Lengkap

Format waktu adalah `best / median` dalam milidetik. Heap adalah byte.

| Versi | N | Best (ms) | Median (ms) | Heap delta (B) |
|---|---:|---:|---:|---:|
| V4 | 4 | 0.3044 | 0.3445 | 0 |
| V4 | 5 | 0.2880 | 0.3705 | 0 |
| V4 | 6 | 0.2708 | 0.3338 | 0 |
| V4 | 7 | 0.3180 | 0.4149 | 0 |
| V4 | 8 | 0.3088 | 0.3971 | 0 |
| V4 | 9 | 0.5005 | 0.6616 | 16,384 |
| V4 | 10 | 0.9450 | 1.0801 | 40,960 |
| V4 | 11 | 3.2625 | 3.6061 | 159,744 |
| V4 | 12 | 11.8985 | 13.2830 | 962,560 |
| V5 | 4 | 0.4039 | 0.5660 | 0 |
| V5 | 5 | 0.4264 | 0.5133 | 0 |
| V5 | 6 | 0.3589 | 0.5376 | 0 |
| V5 | 7 | 0.3812 | 0.5429 | 0 |
| V5 | 8 | 0.4297 | 0.5136 | 0 |
| V5 | 9 | 0.5689 | 0.8405 | 16,384 |
| V5 | 10 | 0.9676 | 1.1390 | 40,960 |
| V5 | 11 | 3.2833 | 4.3646 | 159,744 |
| V5 | 12 | 13.4422 | 14.8572 | 962,560 |
| V6 | 4 | 0.3385 | 0.4811 | 0 |
| V6 | 5 | 0.3449 | 0.4752 | 0 |
| V6 | 6 | 0.3416 | 0.4145 | 0 |
| V6 | 7 | 0.3819 | 0.4405 | 0 |
| V6 | 8 | 0.3516 | 0.4317 | 0 |
| V6 | 9 | 0.4982 | 0.6108 | 16,384 |
| V6 | 10 | 0.9632 | 1.0242 | 40,960 |
| V6 | 11 | 3.0258 | 3.2299 | 159,744 |
| V6 | 12 | 12.6440 | 14.9350 | 962,560 |
| Knight | 4 | 0.3452 | 0.4956 | 0 |
| Knight | 5 | 0.3966 | 0.4546 | 0 |
| Knight | 6 | 0.3709 | 0.4405 | 0 |
| Knight | 7 | 0.3870 | 0.4303 | 0 |
| Knight | 8 | 0.3999 | 0.5154 | 0 |
| Knight | 9 | 0.6038 | 0.8132 | 16,384 |
| Knight | 10 | 1.0329 | 1.3025 | 40,960 |
| Knight | 11 | 3.3239 | 4.1263 | 159,744 |
| Knight | 12 | 14.9131 | 17.2113 | 962,560 |
| V7 | 4 | 0.5462 | 0.6621 | 0 |
| V7 | 5 | 0.5410 | 0.6118 | 0 |
| V7 | 6 | 0.5320 | 0.6033 | 0 |
| V7 | 7 | 0.5016 | 0.5708 | 0 |
| V7 | 8 | 0.5734 | 0.6929 | 0 |
| V7 | 9 | 0.8824 | 1.2206 | 16,384 |
| V7 | 10 | 1.9438 | 2.3567 | 40,960 |
| V7 | 11 | 6.9584 | 8.1217 | 159,744 |
| V7 | 12 | 36.4814 | 40.0282 | 962,560 |
| V8 | 4 | 0.2909 | 0.3805 | 0 |
| V8 | 5 | 0.3087 | 0.4191 | 0 |
| V8 | 6 | 0.3515 | 0.4343 | 0 |
| V8 | 7 | 0.3108 | 0.4139 | 0 |
| V8 | 8 | 0.3945 | 0.4675 | 0 |
| V8 | 9 | 0.6508 | 0.7565 | 16,384 |
| V8 | 10 | 1.3461 | 1.7767 | 40,960 |
| V8 | 11 | 3.7957 | 4.9583 | 159,744 |
| V8 | 12 | 14.1926 | 15.8280 | 962,560 |

### Pengukuran head-to-head V8 dan V9 (run terbaru)

Kedua modul dibangun dengan flag WASM dan harness yang sama. Untuk setiap N dijalankan satu warm-up diikuti delapan modul fresh; setiap versi berjalan dalam proses Node terpisah. Hasil ini mencatat pengukuran head-to-head terbaru, terpisah dari benchmark historis V8 di tabel utama.

| Versi | N | Best (ms) | Median (ms) | Heap delta (B) |
|---|---:|---:|---:|---:|
| V8 | 4 | 0.3288 | 0.4464 | 0 |
| V8 | 5 | 0.3227 | 0.4194 | 0 |
| V8 | 6 | 0.3121 | 0.3679 | 0 |
| V8 | 7 | 0.3455 | 0.4046 | 0 |
| V8 | 8 | 0.3559 | 0.4442 | 0 |
| V8 | 9 | 0.5565 | 0.5750 | 16,384 |
| V8 | 10 | 1.3347 | 1.3749 | 40,960 |
| V8 | 11 | 3.8859 | 4.3164 | 159,744 |
| V8 | 12 | 14.4313 | 15.9330 | 962,560 |
| V9 (Used1D) | 4 | 0.2844 | 0.3550 | 0 |
| V9 (Used1D) | 5 | 0.3541 | 0.4119 | 0 |
| V9 (Used1D) | 6 | 0.2639 | 0.3009 | 0 |
| V9 (Used1D) | 7 | 0.3770 | 0.4132 | 0 |
| V9 (Used1D) | 8 | 0.4165 | 0.4393 | 0 |
| V9 (Used1D) | 9 | 1.1054 | 1.1740 | 16,384 |
| V9 (Used1D) | 10 | 3.4335 | 3.5309 | 40,960 |
| V9 (Used1D) | 11 | 15.2772 | 16.3362 | 159,744 |
| V9 (Used1D) | 12 | 60.6466 | 61.7216 | 962,560 |

### Pengukuran head-to-head V4 dan V10

V4 dan V10 dikompilasi serial dengan flag Emscripten yang sama (`-O2`, C++17, harness runtime, dan `--profiling-funcs`). Setiap N diuji dengan satu warm-up dan delapan modul fresh dalam proses Node terpisah, seperti metode utama.

| Versi | N | Best (ms) | Median (ms) | Heap delta (B) |
|---|---:|---:|---:|---:|
| V4 | 4 | 0.2916 | 0.3280 | 0 |
| V4 | 5 | 0.2741 | 0.3115 | 0 |
| V4 | 6 | 0.2564 | 0.2760 | 0 |
| V4 | 7 | 0.2618 | 0.3200 | 0 |
| V4 | 8 | 0.2704 | 0.3324 | 0 |
| V4 | 9 | 0.4060 | 0.4837 | 16,384 |
| V4 | 10 | 0.7057 | 0.8141 | 40,960 |
| V4 | 11 | 2.0551 | 2.4190 | 159,744 |
| V4 | 12 | 7.5724 | 8.4694 | 962,560 |
| V10 | 4 | 0.2329 | 0.3025 | 0 |
| V10 | 5 | 0.3016 | 0.3273 | 0 |
| V10 | 6 | 0.2905 | 0.3501 | 0 |
| V10 | 7 | 0.2795 | 0.3289 | 0 |
| V10 | 8 | 0.3268 | 0.3630 | 0 |
| V10 | 9 | 0.3639 | 0.4321 | 16,384 |
| V10 | 10 | 0.5554 | 0.7577 | 40,960 |
| V10 | 11 | 1.5573 | 2.0886 | 159,744 |
| V10 | 12 | 5.0291 | 6.5859 | 962,560 |

| Versi | Jumlah best N=4..12 (ms) | Jumlah median N=4..12 (ms) | Heap maksimum (B) |
|---|---:|---:|---:|
| V4 (run head-to-head) | 12.0935 | 13.7542 | 962,560 |
| V10 | 8.9370 | 11.5361 | 962,560 |

Kompilasi serial modul WASM dengan flag identik memerlukan 7,690.3 ms untuk V4 dan 7,846.7 ms untuk V10 pada toolchain lokal. Keduanya melebihi acuan kasar sekitar 5 detik; pengukuran ini belum membuktikan waktu kompilasi V10 aman pada server kompetisi.

### Pengukuran head-to-head V10 dan V11

Kedua modul dibangun berurutan memakai flag WASM dan harness yang sama. Pengukuran runtime menggunakan satu warm-up dan delapan modul fresh untuk setiap N, dengan tiap versi dijalankan dalam proses Node terpisah.

| Versi | N | Best (ms) | Median (ms) | Heap delta (B) |
|---|---:|---:|---:|---:|
| V10 | 4 | 0.2297 | 0.3022 | 0 |
| V10 | 5 | 0.2483 | 0.2923 | 0 |
| V10 | 6 | 0.2510 | 0.3279 | 0 |
| V10 | 7 | 0.2580 | 0.3113 | 0 |
| V10 | 8 | 0.2560 | 0.3193 | 0 |
| V10 | 9 | 0.3378 | 0.4115 | 16,384 |
| V10 | 10 | 0.6162 | 0.7154 | 40,960 |
| V10 | 11 | 1.7717 | 2.0333 | 159,744 |
| V10 | 12 | 6.6507 | 7.1131 | 962,560 |
| V11 | 4 | 0.2306 | 0.3082 | 0 |
| V11 | 5 | 0.2738 | 0.3691 | 0 |
| V11 | 6 | 0.3404 | 0.3907 | 0 |
| V11 | 7 | 0.3413 | 0.4454 | 0 |
| V11 | 8 | 0.3022 | 0.4083 | 0 |
| V11 | 9 | 0.4108 | 0.5620 | 16,384 |
| V11 | 10 | 0.7821 | 1.0099 | 40,960 |
| V11 | 11 | 2.0086 | 2.3507 | 159,744 |
| V11 | 12 | 7.2810 | 8.4629 | 962,560 |

| Versi | Jumlah best N=4..12 (ms) | Jumlah median N=4..12 (ms) | Heap maksimum (B) |
|---|---:|---:|---:|
| V10 (run head-to-head) | 10.6194 | 11.8262 | 962,560 |
| V11 | 11.9708 | 14.3072 | 962,560 |

Waktu kompilasi serial dengan flag identik adalah 5,138.3 ms untuk V10 dan 4,619.6 ms untuk V11. V11 sekitar 12.7% lebih lambat berdasarkan jumlah best dan 21.0% lebih lambat berdasarkan jumlah median; heap maksimum tidak berubah. Walaupun compile time V11 lebih singkat, syarat runtime untuk promosi tidak terpenuhi.

### Pengukuran head-to-head V10 dan V12

V10 dan V12 dibangun serial dengan flag WASM dan harness yang sama. Runtime diukur menggunakan satu warm-up dan delapan modul fresh untuk setiap N; masing-masing versi berjalan dalam proses Node terpisah.

| Versi | N | Best (ms) | Median (ms) | Heap delta (B) |
|---|---:|---:|---:|---:|
| V10 | 4 | 0.2356 | 0.3148 | 0 |
| V10 | 5 | 0.2119 | 0.2462 | 0 |
| V10 | 6 | 0.2429 | 0.2775 | 0 |
| V10 | 7 | 0.2475 | 0.2698 | 0 |
| V10 | 8 | 0.2732 | 0.3256 | 0 |
| V10 | 9 | 0.3136 | 0.3504 | 16,384 |
| V10 | 10 | 0.5738 | 0.5998 | 40,960 |
| V10 | 11 | 1.6848 | 1.7713 | 159,744 |
| V10 | 12 | 6.0444 | 6.2090 | 962,560 |
| V12 | 4 | 0.5702 | 0.6068 | 0 |
| V12 | 5 | 0.6420 | 0.7879 | 0 |
| V12 | 6 | 0.6289 | 0.6733 | 0 |
| V12 | 7 | 0.6148 | 0.6883 | 0 |
| V12 | 8 | 0.5825 | 0.7525 | 0 |
| V12 | 9 | 0.7110 | 0.7395 | 16,384 |
| V12 | 10 | 0.8300 | 0.8516 | 40,960 |
| V12 | 11 | 1.6501 | 1.7479 | 159,744 |
| V12 | 12 | 5.7372 | 5.8561 | 962,560 |

| Versi | Jumlah best N=4..12 (ms) | Jumlah median N=4..12 (ms) | Heap maksimum (B) |
|---|---:|---:|---:|
| V10 (run head-to-head) | 9.8277 | 10.3646 | 962,560 |
| V12 | 11.9667 | 12.7039 | 962,560 |

Kompilasi WASM serial memerlukan 5,993.8 ms untuk V10 dan 5,109.7 ms untuk V12. V12 sekitar 21.8% lebih lambat berdasarkan jumlah best dan 22.6% berdasarkan median, meskipun compile time lebih pendek; heap maksimum tetap sama. V12 lebih cepat pada N=11 dan N=12, tetapi overhead template-recursion dan leaf-output pada ukuran yang lebih kecil membuat agregat keseluruhan lebih lambat.

### Pengukuran head-to-head V12 dan V13

Kedua modul WASM memakai flag kompilasi dan harness identik. Setiap N mendapat satu warm-up serta delapan pengukuran pada modul fresh dalam proses Node terpisah. Karena keunggulan pada run pertama kecil, pasangan diukur ulang untuk memeriksa konsistensinya.

| Versi | N | Best run 1 (ms) | Median run 1 (ms) | Heap delta (B) |
|---|---:|---:|---:|---:|
| V12 | 4 | 0.5816 | 0.6796 | 0 |
| V12 | 5 | 0.6374 | 0.7360 | 0 |
| V12 | 6 | 0.6154 | 0.7505 | 0 |
| V12 | 7 | 0.6813 | 0.7696 | 0 |
| V12 | 8 | 0.5769 | 0.7368 | 0 |
| V12 | 9 | 0.7453 | 0.8182 | 16,384 |
| V12 | 10 | 0.7865 | 0.8931 | 40,960 |
| V12 | 11 | 1.6655 | 1.8638 | 159,744 |
| V12 | 12 | 5.9775 | 6.3065 | 962,560 |
| V13 | 4 | 0.6163 | 0.6839 | 0 |
| V13 | 5 | 0.6385 | 0.7853 | 0 |
| V13 | 6 | 0.6131 | 0.8179 | 0 |
| V13 | 7 | 0.6813 | 0.7356 | 0 |
| V13 | 8 | 0.6120 | 0.6590 | 0 |
| V13 | 9 | 0.7477 | 0.8195 | 16,384 |
| V13 | 10 | 0.8007 | 0.8727 | 40,960 |
| V13 | 11 | 1.8963 | 2.0593 | 159,744 |
| V13 | 12 | 5.6175 | 5.8554 | 962,560 |

| Run | Versi | Jumlah best N=4..12 (ms) | Jumlah median N=4..12 (ms) | Heap maksimum (B) |
|---|---|---:|---:|---:|
| 1 | V12 | 12.2674 | 13.5539 | 962,560 |
| 1 | V13 | 12.2234 | 13.2886 | 962,560 |
| 2 | V12 | 12.8020 | 13.7990 | 962,560 |
| 2 | V13 | 12.8071 | 14.5361 | 962,560 |

Compile WASM serial dengan flag identik memerlukan 5,419.2 ms untuk V12 dan 4,765.8 ms untuk V13. Run pertama memberi keunggulan tipis pada V13 (0.36% untuk jumlah best; 1.96% untuk median), tetapi run kedua berbalik tipis pada best dan median (V13 masing-masing 0.04% dan 5.34% lebih lambat). Jadi kemenangan runtime tidak konsisten dan V13 tidak dipromosikan. Heap maksimum sama untuk kedua versi.

### Pengukuran head-to-head V12, V13, dan V14

Ketiga modul dibangun dengan flag WASM dan harness yang sama. Setiap N mendapat satu warm-up dan delapan pengukuran pada modul fresh dalam proses Node terpisah.

| Versi | N | Best (ms) | Median (ms) | Heap delta (B) |
|---|---:|---:|---:|---:|
| V12 | 4 | 0.5562 | 0.6361 | 0 |
| V12 | 5 | 0.6316 | 0.6718 | 0 |
| V12 | 6 | 0.5788 | 0.6418 | 0 |
| V12 | 7 | 0.6211 | 0.7408 | 0 |
| V12 | 8 | 0.5649 | 0.6397 | 0 |
| V12 | 9 | 0.7064 | 0.7803 | 16,384 |
| V12 | 10 | 0.8055 | 0.8625 | 40,960 |
| V12 | 11 | 1.6663 | 1.7418 | 159,744 |
| V12 | 12 | 5.6886 | 5.7659 | 962,560 |
| V13 | 4 | 0.5524 | 0.7221 | 0 |
| V13 | 5 | 0.6153 | 0.6972 | 0 |
| V13 | 6 | 0.6132 | 0.7023 | 0 |
| V13 | 7 | 0.6206 | 0.7719 | 0 |
| V13 | 8 | 0.5888 | 0.6195 | 0 |
| V13 | 9 | 0.7398 | 0.9016 | 16,384 |
| V13 | 10 | 0.7515 | 0.8569 | 40,960 |
| V13 | 11 | 1.8391 | 2.0095 | 159,744 |
| V13 | 12 | 6.1772 | 6.5163 | 962,560 |
| V14 | 4 | 2.0782 | 2.2915 | 0 |
| V14 | 5 | 2.4968 | 2.6289 | 0 |
| V14 | 6 | 2.3444 | 2.6563 | 0 |
| V14 | 7 | 2.5014 | 2.6330 | 0 |
| V14 | 8 | 2.3913 | 2.5186 | 0 |
| V14 | 9 | 2.8030 | 3.4364 | 16,384 |
| V14 | 10 | 3.4754 | 4.5571 | 40,960 |
| V14 | 11 | 8.6088 | 10.5859 | 159,744 |
| V14 | 12 | 31.0473 | 34.2945 | 962,560 |

| Versi | Jumlah best N=4..12 (ms) | Jumlah median N=4..12 (ms) | Heap maksimum (B) | Compile WASM (ms) |
|---|---:|---:|---:|---:|
| V12 | 11.8194 | 12.4805 | 962,560 | 5,585.4 |
| V13 | 12.4979 | 13.7973 | 962,560 | 5,783.9 |
| V14 | 57.7466 | 65.6021 | 962,560 | 10,977.7 |

V14 terverifikasi menghasilkan seluruh 14,200 solusi N=12 tanpa duplikat, tetapi jumlah best-nya sekitar 4.9 kali V12 dan 4.6 kali V13. Median dan waktu compile juga paling tinggi; heap tidak berkurang karena `pushBoard` tetap membuat buffer inner-vector untuk tiap papan, dan output lengkap harus tetap disimpan.

### Pengukuran ulang V14 dan head-to-head V12/V15

Pengukuran ulang V14 yang dilaporkan setelah benchmark sebelumnya mencatat **17.5 ms best** dan **17.7 ms median**. Cakupan agregasi angka ini tidak dinyatakan; karena tidak tersedia data per-N, heap, atau compile untuk rerun tersebut, angka lama dipertahankan sebagai rekaman run sebelumnya dan kedua hasil tidak dibandingkan seolah-olah cakupannya sama. Pada benchmark V14, pemeriksaan prefix kanonik D4 dilakukan pada banyak node: tiap pemeriksaan membentuk transformasi posisi parsial, membandingkan prefix dalam beberapa orientasi, serta menambah cabang kontrol dan akses array. Sebaliknya, simetri refleksi 2-fold hanya memangkas setengah cabang pada akar dan membuat pasangan cermin di daun. Penghematan node D4 tidak mengimbangi kerja ekstra di setiap node; pruning sederhana berbasis bitmask tetap lebih murah.

V12 dan V15 dikompilasi serial dengan em++ `-O2`, C++17, `--profiling-funcs`, dan harness `Tester/Harness/nqueen_runtime.cpp`. Setiap N menjalani satu warm-up dan delapan pengukuran, masing-masing pada proses Node dan modul WASM baru; GC dilakukan sebelum interval waktu. `Heap delta` diukur setelah solve dan sebelum pack. Waktu compile dicatat terpisah.

| Versi | N | Best (ms) | Median (ms) | Heap delta (B) |
|---|---:|---:|---:|---:|
| V12 | 4 | 0.5412 | 0.5963 | 0 |
| V12 | 5 | 0.5602 | 0.6252 | 0 |
| V12 | 6 | 0.5181 | 0.5823 | 0 |
| V12 | 7 | 0.5876 | 0.6581 | 0 |
| V12 | 8 | 0.5360 | 0.6337 | 0 |
| V12 | 9 | 0.6111 | 0.6954 | 16,384 |
| V12 | 10 | 0.7104 | 0.7495 | 40,960 |
| V12 | 11 | 1.5825 | 1.7116 | 159,744 |
| V12 | 12 | 5.2636 | 5.3488 | 962,560 |
| V15 | 4 | 0.3939 | 0.4515 | 0 |
| V15 | 5 | 0.3648 | 0.3891 | 0 |
| V15 | 6 | 0.3825 | 0.5077 | 0 |
| V15 | 7 | 0.3845 | 0.4057 | 0 |
| V15 | 8 | 0.3802 | 0.4435 | 0 |
| V15 | 9 | 0.4651 | 0.4790 | 16,384 |
| V15 | 10 | 0.7084 | 0.7303 | 40,960 |
| V15 | 11 | 1.6410 | 1.8095 | 159,744 |
| V15 | 12 | 7.0296 | 7.4987 | 962,560 |

| Versi | Jumlah best N=4..12 (ms) | Jumlah median N=4..12 (ms) | Heap maksimum (B) | Compile WASM (ms) |
|---|---:|---:|---:|---:|
| V12 | 10.9107 | 11.6011 | 962,560 | 8,639.9 |
| V15 | 11.7500 | 12.7150 | 962,560 | 4,365.8 |

V15 lulus verifikasi untuk N=4–12 dan menghasilkan himpunan solusi yang sama dengan V12. Walaupun compile time turun sekitar 49.5%, runtime agregat memburuk: best +7.7% dan median +9.6%; pada N=12 best V15 7.0296 ms, 33.6% lebih lambat dari V12 5.2636 ms. Array status per kedalaman menghindari `call`/`ret`, tetapi membawa pembacaan/penulisan state stack linear-memory pada tiap langkah; overhead tersebut terutama terlihat pada N=12. Heap maksimum identik. V15 tidak dipromosikan, dan solver aktif dikembalikan ke V12.

| Versi | Jumlah best N=4..12 (ms) | Jumlah median N=4..12 (ms) | Heap maksimum (B) |
|---|---:|---:|---:|
| V4 | 18.0965 | 20.4916 | 962,560 |
| V5 | 20.2621 | 23.8747 | 962,560 |
| V6 | 18.8897 | 22.0429 | 962,560 |
| Knight | 21.7733 | 25.7897 | 962,560 |
| V7 | 48.9602 | 54.8681 | 962,560 |
| V8 | 21.6416 | 25.4348 | 962,560 |

Pada run head-to-head terbaru di atas, V8 mencatat jumlah best 21.8734 ms dan jumlah median 24.2816 ms; V9 mencatat 82.1586 ms dan 84.6829 ms. Dengan demikian V9 sekitar 3.76 kali lebih lambat berdasarkan jumlah best. Pengukuran heap identik pada setiap N, dengan maksimum 962,560 byte. Array `used` tidak mengurangi biaya keluaran dan, pada N besar, pemeriksaan serta pembaruan beberapa indeks array lebih mahal daripada operasi bitmask register.

## Analisis dan Temuan

1. **D4 tidak otomatis mempercepat implementasi.** V7 lulus validasi dan mengeluarkan semua orbit transformasi unik, tetapi total best lokalnya 48.9602 ms dibanding 18.8897 ms pada V6, sekitar 159% lebih lambat pada pengukuran terakhir. Pemeriksaan prefix untuk tujuh transformasi dan pembentukan/pembandingan orbit menambah biaya yang lebih besar daripada penghematan pencarian. Karena V7 tidak lebih cepat, kode ini tidak dipromosikan ke `Solver/fiks/nQueens.cpp`.
2. **Kelengkapan orbit perlu dijaga.** Ukuran orbit D4 dapat kurang dari delapan bila solusi memiliki simetri. V7 membandingkan transformasi untuk menghindari duplikat; menambahkan delapan hasil secara buta akan gagal validasi.
3. **Value ordering bukan branch pruning.** Knight ordering mengunjungi kandidat legal yang sama dengan LSB; ia mengubah urutan, bukan ruang solusi. Pada pengukuran berpasangan sebelumnya, jumlah best time per N ialah 13.2313 ms untuk LSB dan 14.5629 ms untuk Knight (+10.06%). Variasi urutan dapat membuat satu kasus sedikit lebih cepat dan kasus lain lebih lambat, tetapi tidak menghapus node yang hanya berbeda urutan.
4. **Output mendominasi penggunaan memori.** Semua versi mengembalikan jumlah papan yang sama, sehingga heap delta sama pada setiap N. Untuk N=12, hasil memakai 962,560 byte dalam pengukuran lokal dan masih di bawah target 1.097 MB. `vector<vector<int>>` mengharuskan penyimpanan semua koordinat dan alokasi inner-vector; mengurangi node pencarian tidak menghapus kebutuhan menyimpan hasil akhir.
5. **Peran unrolling.** Menangani dua baris terakhir sekaligus mengurangi loop/dispatch pada bagian akhir, tetapi tidak mengubah batas kompleksitas pencarian dan tidak mengurangi jumlah papan keluaran.
6. **Kompleksitas.** Batas atas longgar backtracking adalah `O(N!)` penempatan parsial, dengan pruning bitmask yang menolak konflik sebelum memperluas cabang. Biaya menulis semua hasil memiliki batas bawah `Omega(S*N)`, dengan `S` jumlah solusi. Ruang bantu pencarian adalah `O(N)` untuk posisi dan stack mask; ruang total termasuk output adalah `Theta(S*N)`. Best/average case bergantung pada cabang legal dan pruning aktual, sehingga tidak tepat menyatakan reduksi `75–87.5%` tanpa pengukuran jumlah node.
7. **V8 vs V4.** Pada pengukuran berpasangan yang sama, total best V4 adalah 17.8959 ms dan V8 21.6416 ms, sekitar 20.9% lebih lambat. Heap maksimum sama. Pemisahan fungsi mirror/single, salinan rentang vector, dan leaf unrolling tidak cukup mengimbangi overhead tambahan pada pohon rekursif ini; V8 karena itu tidak dipromosikan ke solver aktif. Uji head-to-head terpisah untuk atribut compiler memberi 20.3728 ms dengan `hot, flatten` dan 20.6536 ms tanpa atribut; atribut dipertahankan pada berkas eksperimen, tetapi keunggulan kecil itu tidak membalikkan hasil terhadap V4.
8. **V9 (1D `used`) vs register bitmask.** V9 menghasilkan solusi valid, unik, dan jumlah yang tepat untuk N=4–12; himpunannya identik dengan V8. Namun, pada benchmark head-to-head jumlah best V9 82.1586 ms berbanding 21.8734 ms untuk V8, sedangkan jumlah median 84.6829 ms berbanding 24.2816 ms. Heap maksimum sama karena representasi status konflik hanyalah ruang bantu kecil dan seluruh papan tetap harus dikembalikan. Eksperimen ini menunjukkan bahwa format 1D tidak otomatis lebih cepat: meski indeks aritmetiknya sederhana, kandidat membutuhkan akses dan undo beberapa array flags, sementara V8 memakai operasi bitmask langsung. V9 tidak dipromosikan ke solver aktif.

9. **V10 template specialization.** V10 mengembalikan seluruh solusi unik yang sama dengan V4 dan mencatat jumlah best 8.9370 ms serta median 11.5361 ms, dibanding 12.0935/13.7542 ms untuk V4 pada run head-to-head; peningkatan best sekitar 26.1%. Heap maksimum tetap 962,560 byte. Ini mendukung dugaan bahwa mengkhususkan N dan menghapus parameter dinamis dari rekursi mengurangi overhead pencarian. Namun, compile WASM V10 tercatat 7.8467 s dibanding 7.6903 s untuk V4, keduanya di atas acuan lokal sekitar 5 s. V10 belum dipromosikan sampai batas compile dapat diverifikasi pada toolchain kompetisi.
10. **V11 unrolling dua baris terakhir.** V11 lolos validasi dan menghasilkan set solusi yang sama dengan V10. Unrolling dan pengisian slot vector langsung tidak meningkatkan runtime pada benchmark ini: jumlah best V11 11.9708 ms vs 10.6194 ms untuk V10 (+12.7%), dan jumlah median 14.3072 ms vs 11.8262 ms (+21.0%). Heap maksimum keduanya sama, 962,560 byte. Menginisialisasi `vector<vector<int>>(count, vector<int>(N))` memang menempatkan konstruksi buffer sebelum pencarian, tetapi setiap inner vector tetap memiliki alokasi buffer sendiri; hal itu tidak menghilangkan alokasi output atau heap yang dipakai. V11 tidak dipromosikan karena lebih lambat, meskipun compile lokal lebih singkat (4.6196 s vs 5.1383 s).
11. **V12 compile-time row recursion.** V12 lulus validasi oracle dan set solusinya identik dengan V10. Compile WASM lebih singkat (5.1097 s vs 5.9938 s), tetapi runtime agregatnya lebih lambat: jumlah best 11.9667 vs 9.8277 ms (+21.8%) dan median 12.7039 vs 10.3646 ms (+22.6%). Heap maksimum sama. Template recursion menambah spesialisasi kode tetapi tidak mengurangi jumlah cabang yang harus dienumerasi, dan overhead keluaran/call footprint meniadakan penghematan pada N kecil-menengah. Karena tidak mengalahkan V10 secara runtime, V12 tidak dipromosikan.
12. **V13 unrolling pada Row=N-2.** V13 lulus validasi dan membuat solusi cermin langsung ke vector hasil, namun runtime head-to-head tidak menunjukkan kemenangan yang konsisten terhadap V12. Pada run pertama V13 sedikit lebih cepat; run kedua hampir seri untuk best tetapi lebih lambat pada median. Compile time turun dari 5.4192 s ke 4.7658 s dan heap tidak berubah. Karena selisih runtime kecil/noisy dan tidak terulang, V13 tidak dipromosikan berdasarkan kriteria runtime.
13. **V14 prefix canonical D4 dan output slots.** V14 lulus verifier dan mencocokkan set solusi V12/V13 untuk N=4–12. Pemeriksaan prefix transformasi D4 di tiap kedalaman memang dapat menolak prefix nonkanonik, tetapi menambah transformasi posisi, pembandingan prefix, akses array, dan percabangan kontrol pada banyak node. Run awal yang memiliki tabel lengkap mencatat total 57.7466/65.6021 ms best/median; pengukuran ulang yang dilaporkan kemudian mencatat 17.5/17.7 ms, tetapi cakupan agregasi angka baru tidak dinyatakan. Dalam pengukuran lengkap, pengecekan kanonik D4 lebih mahal daripada simetri refleksi 2-fold yang hanya membatasi akar dan menyalin pasangan di daun. Penggunaan output slots tidak mengurangi heap delta 962,560 byte. N ganjil dengan ratu baris pertama di tengah juga tidak boleh dibuang: N=5 memiliki solusi `[2,0,3,1,4]` dan `[2,4,1,3,0]`. V14 tidak dipromosikan.
14. **V15 iterative stack masks.** Verifikasi memastikan V15 valid, unik, berjumlah tepat, dan set solusinya identik dengan V12 untuk N=4–12. Compile time turun dari 8.6399 s menjadi 4.3658 s, tetapi runtime agregat naik dari 10.9107/11.6011 ms menjadi 11.7500/12.7150 ms best/median. Pada N=12, V15 memerlukan 7.0296 ms vs 5.2636 ms untuk V12. Mengganti call/ret rekursi dengan loop tidak cukup untuk mengatasi load/store array mask tiap tingkat; heap output tetap 962,560 byte. Karena tidak melewati kriteria runtime, V15 tidak dipromosikan dan solver aktif menggunakan V12.

Angka waktu sangat sensitif terhadap beban host dan gangguan scheduler; tabel ini adalah satu benchmark lokal, bukan jaminan performa leaderboard. Pengukuran leaderboard harus dilakukan dengan tool dan workload submission yang sama.
