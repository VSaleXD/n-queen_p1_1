# Panduan Presentasi: Solver Normal N-Queens V17

Dokumen ini menjelaskan cara kerja `nQueenv17.cpp` dengan istilah sederhana,
sehingga alurnya mudah diterangkan saat presentasi.

## 1. Masalah yang diselesaikan

Tempatkan tepat satu ratu pada setiap baris papan berukuran `N x N`. Tidak
boleh ada dua ratu yang saling menyerang. Ratu menyerang secara horizontal,
vertikal, dan diagonal.

Fungsi solver mengembalikan **semua konfigurasi yang valid**. Satu konfigurasi
disimpan sebagai array kolom:

```text
pos[r] = kolom tempat ratu pada baris r
```

Contohnya, `[1, 3, 0, 2]` berarti:

| Baris | Kolom ratu |
|---:|---:|
| 0 | 1 |
| 1 | 3 |
| 2 | 0 |
| 3 | 2 |

Koordinat dimulai dari nol.

## 2. Gagasan utama

V17 menggunakan **backtracking dengan bitmask**:

1. Isi papan dari baris paling atas ke bawah.
2. Pada suatu baris, hitung kolom yang tidak sedang diserang.
3. Coba satu kolom yang aman.
4. Perbarui informasi kolom dan diagonal yang diserang.
5. Jika baris berikutnya tidak memiliki langkah legal, hentikan cabang itu
   seketika dan kembali mencoba pilihan lain.
6. Jika semua baris terisi, simpan konfigurasi.

Backtracking berarti solver membuat pilihan sementara, meneruskan pencarian,
dan mundur jika pilihan itu tidak dapat menghasilkan solusi.

## 3. Representasi bitmask

Satu bit mewakili satu kolom papan. Untuk `N = 8`, misalnya, mask papan
memiliki delapan bit aktif:

```text
full = 11111111₂
```

V17 membawa tiga mask:

| Mask | Arti |
|---|---|
| `columns` | Kolom yang sudah dipakai ratu sebelumnya |
| `diagonalLeft` | Kolom yang diserang diagonal dari arah kiri pada baris saat ini |
| `diagonalRight` | Kolom yang diserang diagonal dari arah kanan pada baris saat ini |

Kolom yang masih dapat dipilih dihitung dengan:

```text
available = full & ~(columns | diagonalLeft | diagonalRight)
```

`|` menggabungkan bit serangan, `~` membalik bit, dan `& full` membatasi
hasilnya agar hanya mencakup kolom papan.

Untuk mengambil satu pilihan, solver mengambil bit aktif paling rendah:

```text
bit = available & (0 - available)
available ^= bit
```

Operasi pertama memilih satu kolom; operasi kedua menghapus pilihan itu dari
daftar agar kandidat berikutnya bisa dicoba. Posisi bit diubah menjadi nomor
kolom menggunakan `__builtin_ctz(bit)`, yaitu jumlah bit nol di sebelah kanan
bit aktif tersebut.

## 4. Memperbarui serangan

Setelah ratu diletakkan pada kolom `bit`, status untuk baris berikutnya ialah:

```text
nextCols = columns | bit
nextD1   = ((diagonalLeft | bit) << 1) & full
nextD2   =  (diagonalRight | bit) >> 1
```

Kolom tetap terpakai pada semua baris. Serangan diagonal bergeser satu posisi
ke kiri atau kanan ketika pencarian turun ke baris berikutnya. Mask `full`
membuang bit yang bergeser keluar dari papan.

### Pruning: berhenti lebih awal

Sebelum turun ke rekursi, V17 menghitung apakah baris selanjutnya masih punya
kolom aman:

```text
nextAvailable = full & ~(nextCols | nextD1 | nextD2)
```

Jika hasilnya nol, tidak mungkin menempatkan ratu pada baris berikutnya.
Cabang itu langsung dilewati. Ini disebut **pruning**: menghindari eksplorasi
lanjutan untuk pilihan yang sudah pasti gagal.

## 5. Mengurangi pencarian dengan simetri

Papan kosong simetris terhadap pencerminan vertikal. Jika sebuah solusi
memiliki ratu pertama di kolom kiri, pencerminannya memiliki ratu pertama di
kolom kanan.

V17 hanya mencari kolom paruh kiri untuk ratu pada baris pertama. Setiap
solusi yang ditemukan langsung diikuti solusi cerminnya:

```text
pos[r] = (N - 1) - pos[r]
```

Setelah menyalin cerminan ke hasil, posisi dikembalikan agar pencarian dapat
melanjutkan tanpa mengubah state yang sedang dipakai.

Untuk `N` ganjil, ada satu kolom tengah yang tidak termasuk paruh kiri maupun
kanan. V17 menangani cabang tengah secara terpisah. Pada cabang ini, baris
kedua hanya dicoba pada paruh kiri; cermin dari setiap hasilnya melengkapi
pasangan di paruh kanan. Dengan demikian, pencarian tidak menggandakan kerja,
tetapi hasil yang dikembalikan tetap lengkap.

## 6. Unrolling dua baris terakhir

Fungsi `backtrack<N, Row>` menggunakan ukuran papan `N` dan nomor baris `Row`
sebagai parameter template. Compiler membuat versi khusus untuk setiap
kombinasi tersebut.

Ketika `Row == N - 2`, V17 tidak membuat dua pemanggilan rekursif tambahan.
Fungsi langsung:

1. mencoba setiap kolom yang aman pada baris `N - 2`;
2. menghitung kolom aman pada baris `N - 1`;
3. menyimpan solusi dan pencerminannya.

Teknik menyelesaikan beberapa langkah terakhir langsung disebut **unrolling**.
Manfaat utamanya adalah mengurangi overhead pemanggilan fungsi di daun
pencarian; aturan validitas tetap sama.

## 7. Flowchart

```mermaid
flowchart TD
    A["Mulai: solveNQueens(N)"] --> B{"N valid?"}
    B -- "Tidak" --> Z["Kembalikan kosong"]
    B -- "Ya" --> C{"N = 1, 2, atau 3?"}
    C -- "N = 1" --> C1["Kembalikan [[0]]"]
    C -- "N = 2 atau 3" --> Z
    C -- "N = 4..12" --> D["Pilih solveFixed<N>"]
    D --> E["Pilih posisi ratu baris pertama"]
    E --> F["Hitung kolom aman dengan bitmask"]
    F --> G{"Ada kolom aman?"}
    G -- "Tidak" --> H["Mundur dan coba pilihan berikutnya"]
    G -- "Ya" --> I["Ambil satu bit / kolom"]
    I --> J["Perbarui mask kolom dan diagonal"]
    J --> K{"Baris berikutnya punya pilihan?"}
    K -- "Tidak" --> H
    K -- "Ya" --> L{"Dua baris terakhir?"}
    L -- "Tidak" --> M["Panggil backtrack untuk baris berikutnya"]
    M --> F
    L -- "Ya" --> N["Selesaikan dua baris langsung"]
    N --> O["Simpan papan dan pencerminannya"]
    O --> H
    H --> P{"Masih ada pilihan pencarian?"}
    P -- "Ya" --> F
    P -- "Tidak" --> Q["Kembalikan semua solusi"]
```

## 8. Pseudocode singkat

```text
solve(N):
    tangani N yang tidak valid dan kasus N = 1, 2, 3
    siapkan daftar hasil dengan kapasitas jumlah solusi yang diketahui

    untuk tiap kolom paruh kiri pada baris pertama:
        jalankan DFS

    jika N ganjil:
        proses kolom tengah baris pertama
        batasi pilihan baris kedua pada paruh kiri

    kembalikan semua solusi

DFS(baris, mask kolom, mask diagonal kiri, mask diagonal kanan):
    hitung semua kolom aman
    selama masih ada kolom aman:
        ambil satu kolom
        perbarui ketiga mask
        jika baris selanjutnya tidak punya pilihan:
            lanjut ke kandidat berikutnya
        jika sedang di dua baris terakhir:
            selesaikan kedua baris secara langsung
            simpan solusi dan pencerminannya
        selain itu:
            DFS(baris berikutnya)
```

## 9. Contoh pencarian untuk N = 4

Misalkan ratu pertama ditempatkan di kolom `0`.

1. Pada baris 0, kolom 0 menjadi terpakai; diagonal menyerang kolom 1 pada
   baris 1.
2. Pada baris 1, solver membentuk `available` dan mencoba satu per satu kolom
   yang aman.
3. Setiap kali menempatkan ratu, mask digeser untuk menghitung ancaman pada
   baris selanjutnya.
4. Jika sebuah pilihan membuat baris berikutnya tidak punya kolom aman,
   cabang berhenti dan solver kembali ke baris sebelumnya.
5. Ketika pencarian menemukan `[1, 3, 0, 2]`, ia juga menambahkan cermin
   `[2, 0, 3, 1]`.

Untuk N=4, kedua konfigurasi itulah seluruh solusi.

## 10. Kompleksitas

- **Waktu terburuk:** eksponensial, dapat dinyatakan dengan batas kasar
  `O(N!)`, karena solver mencoba penempatan per baris. Bitmask, pruning, dan
  pemangkasan simetri mengurangi pekerjaan dalam praktik.
- **Memori pencarian:** `O(N)` untuk posisi ratu dan kedalaman rekursi.
- **Memori keluaran:** `O(SN)`, dengan `S` jumlah solusi yang dikembalikan.
  Memori ini memang diperlukan karena kontrak meminta seluruh solusi.

Tabel jumlah solusi yang digunakan untuk `reserve()`:

| N | Jumlah solusi |
|---:|---:|
| 1 | 1 |
| 2 | 0 |
| 3 | 0 |
| 4 | 2 |
| 5 | 10 |
| 6 | 4 |
| 7 | 40 |
| 8 | 92 |
| 9 | 352 |
| 10 | 724 |
| 11 | 2.680 |
| 12 | 14.200 |

Reservasi ini menyiapkan kapasitas **vector luar**. Setiap papan di dalamnya
tetap berupa `vector<int>` tersendiri dan membutuhkan penyimpanan untuk N
kolom.

## 11. Hal penting untuk disampaikan

- **Backtracking** mencoba pilihan secara sistematis dan mundur dari cabang
  yang buntu.
- **Bitmask** menyimpan status serangan sebagai bit sehingga cek dan pembaruan
  dapat dilakukan dengan operasi bit.
- **Pruning** membuang cabang begitu baris berikutnya tidak punya langkah aman.
- **Symmetry breaking** mencari separuh posisi awal, lalu pencerminan
  memastikan seluruh solusi tetap dikeluarkan.
- **Leaf unrolling** menyelesaikan dua baris terakhir tanpa dua tingkat
  rekursi tambahan.
- Solver mengembalikan daftar kolom per baris, bukan matriks papan.

## 12. Cara menjelaskan dalam satu menit

> “Program mengisi papan dari baris atas ke bawah. Tiga bitmask mencatat kolom
> dan diagonal yang sedang diserang, jadi kolom aman dapat dihitung dengan
> operasi bit yang cepat. Setiap pilihan dijelajahi dengan backtracking; kalau
> baris berikutnya sudah tidak punya tempat aman, cabang langsung dipangkas.
> Karena papan kosong simetris kiri-kanan, program mencari separuh posisi awal
> saja lalu menambahkan cermin dari setiap solusi. Dua baris terakhir
> diselesaikan langsung untuk mengurangi pemanggilan rekursi.”
