#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ITEMS 200
#define MAX_CART_LINES 50
#define MAX_HARGA 100000000
#define MAX_STOK 100000
#define MAX_BAYAR 1000000000000000LL

typedef struct
{
    char kode[16];
    char nama[30];
    char kategori[16];
    int harga;
    int stok;
} Item;

typedef struct
{
    int idx_item;
    int qty;
} LineItem;

typedef struct
{
    LineItem lines[MAX_CART_LINES];
    int count;
} Cart;

typedef struct
{
    int transaksi;
    long long omzet;
    int terjual[MAX_ITEMS];
    long long pendapatan[MAX_ITEMS];
} Report;

typedef struct
{
    char teks[27];
} Rupiah;

// ====== DATA KATALOG AWAL ======
Item items[MAX_ITEMS] = {
    {"BRG001", "Indomie Goreng", "Makanan", 3500, 120},
    {"BRG002", "Aqua 600ml", "Minuman", 4000, 200},
    {"BRG003", "Telur (1 butir)", "Sembako", 2500, 300},
    {"BRG004", "Gula 1kg", "Sembako", 14000, 50},
    {"BRG005", "Minyak 1L", "Sembako", 18000, 40},
    {"BRG006", "Beras 5kg", "Sembako", 68000, 30},
    {"BRG007", "Kopi Sachet", "Minuman", 2000, 150},
    {"BRG008", "Susu UHT 1L", "Minuman", 22000, 60},
    {"BRG009", "Snack Ring", "Snack", 5000, 100},
    {"BRG010", "Sabun Mandi", "Kebersihan", 7000, 80}};
int n_items = 10;

// ====== INPUT DAN TAMPILAN ======

void clear_input_buffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

void clear_screen(void)
{
#ifdef _WIN32
    system("cls");
#else
    printf("\033[2J\033[H");
#endif
}

// Membaca satu baris tanpa spasi di kedua ujungnya. Mengembalikan 0 kalau barisnya kosong.
// Program ditutup kalau input habis (Ctrl+D, atau docker run tanpa -it), karena tanpa itu
// menu akan berulang tanpa henti.
int read_text(const char *prompt, char *buf, size_t size)
{
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, (int)size, stdin) == NULL)
    {
        puts("\nInput habis, program ditutup.");
        exit(EXIT_SUCCESS);
    }
    if (strchr(buf, '\n') == NULL)
        clear_input_buffer();

    size_t awal = strspn(buf, " \t");
    size_t akhir = strlen(buf);
    while (akhir > awal && isspace((unsigned char)buf[akhir - 1]))
        akhir--;
    memmove(buf, buf + awal, akhir - awal);
    buf[akhir - awal] = '\0';
    return buf[0] != '\0';
}

// Mengembalikan -1 kalau isinya bukan angka 0 sampai max.
long long read_number(const char *prompt, long long max)
{
    char buf[32];
    if (!read_text(prompt, buf, sizeof buf))
        return -1;

    long long n = 0;
    for (const char *p = buf; *p; p++)
    {
        if (!isdigit((unsigned char)*p))
            return -1;
        n = n * 10 + (*p - '0');
        if (n > max)
            return -1;
    }
    return n;
}

void to_upper(char *s)
{
    for (; *s; s++)
        *s = (char)toupper((unsigned char)*s);
}

int contains_ignore_case(const char *teks, const char *cari)
{
    for (; *teks; teks++)
    {
        size_t i = 0;
        while (cari[i] && tolower((unsigned char)teks[i]) == tolower((unsigned char)cari[i]))
            i++;
        if (!cari[i])
            return 1;
    }
    return 0;
}

// 68000 menjadi "68.000". Hasilnya struct supaya bisa langsung dipakai di dalam printf.
Rupiah rupiah(long long n)
{
    Rupiah r;
    char angka[21];
    int len = snprintf(angka, sizeof angka, "%lld", n);
    int j = 0;
    for (int i = 0; i < len; i++)
    {
        if (i > 0 && (len - i) % 3 == 0)
            r.teks[j++] = '.';
        r.teks[j++] = angka[i];
    }
    r.teks[j] = '\0';
    return r;
}

void print_line(char c, int n)
{
    while (n-- > 0)
        putchar(c);
    putchar('\n');
}

int pilihOpsi(void)
{
    puts("===== MiniPOS Warung Sejahtera =====");
    puts("1. Lihat Katalog");
    puts("2. Cari Barang");
    puts("3. Tambah ke Keranjang");
    puts("4. Lihat/Edit Keranjang");
    puts("5. Checkout (Hitung & Cetak Struk)");
    puts("6. Laporan Penjualan");
    puts("7. Admin (Tambah Barang/Ubah Harga/Restock)");
    puts("0. Keluar");
    return (int)read_number("Pilih: ", 7);
}

// ====== KATALOG ======

void printItemHeader(void)
{
    printf("\n%-7s %-29s %-15s %11s %6s\n", "Kode", "Nama", "Kategori", "Harga", "Stok");
    print_line('-', 72);
}

void printItemRow(const Item *it)
{
    printf("%-7s %-29s %-15s %11s %6d\n", it->kode, it->nama, it->kategori,
           rupiah(it->harga).teks, it->stok);
}

void printCatalog(const Item *item, int n)
{
    printItemHeader();
    for (int i = 0; i < n; i++)
        printItemRow(&item[i]);
    print_line('-', 72);
}

void searchItems(const Item *item, int n)
{
    char cari[30];
    if (!read_text("Kode atau sebagian nama barang: ", cari, sizeof cari))
    {
        puts("Isi kode atau nama barangnya dulu.");
        return;
    }

    int found = 0;
    for (int i = 0; i < n; i++)
    {
        if (!contains_ignore_case(item[i].kode, cari) && !contains_ignore_case(item[i].nama, cari))
            continue;
        if (found++ == 0)
            printItemHeader();
        printItemRow(&item[i]);
    }

    if (found == 0)
        puts("Data tidak ditemukan.");
    else
        printf("\n%d barang ditemukan.\n", found);
}

int findItemByCode(const Item *item, int n, const char *kode)
{
    for (int i = 0; i < n; i++)
    {
        if (strcmp(item[i].kode, kode) == 0)
            return i;
    }
    return -1;
}

int askItemIndex(const Item *item, int n)
{
    char kode[16];
    read_text("Kode barang (contoh: BRG001): ", kode, sizeof kode);
    to_upper(kode);

    int idx = findItemByCode(item, n, kode);
    if (idx == -1)
        puts("Kode tidak ditemukan.");
    else
        printf("%s, Rp%s, stok %d\n", item[idx].nama, rupiah(item[idx].harga).teks, item[idx].stok);
    return idx;
}

// ====== KERANJANG ======

long long calc_subtotal(const Cart *cart, const Item *item)
{
    long long sum = 0;
    for (int i = 0; i < cart->count; i++)
        sum += (long long)item[cart->lines[i].idx_item].harga * cart->lines[i].qty;
    return sum;
}

// Barang yang sudah ada di keranjang ditambah qty-nya, bukan dibuatkan baris baru.
int addToCart(Cart *cart, int idx_item, int qty, const Item *item)
{
    int i = 0;
    while (i < cart->count && cart->lines[i].idx_item != idx_item)
        i++;
    if (i == MAX_CART_LINES)
        return 0;

    int sudah_ada = i < cart->count ? cart->lines[i].qty : 0;
    if (qty <= 0 || qty > item[idx_item].stok - sudah_ada)
        return 0;

    cart->lines[i].idx_item = idx_item;
    cart->lines[i].qty = sudah_ada + qty;
    if (i == cart->count)
        cart->count++;
    return 1;
}

void cashierAddItem(Cart *cart, const Item *item, int n)
{
    int idx = askItemIndex(item, n);
    if (idx == -1)
        return;

    int qty = (int)read_number("Qty: ", MAX_STOK);
    if (addToCart(cart, idx, qty, item))
        puts("Berhasil ditambahkan ke keranjang.");
    else
        puts("Gagal: qty tidak valid, melebihi stok, atau keranjang penuh.");
}

void removeCartLine(Cart *cart, int line)
{
    for (int i = line; i < cart->count - 1; i++)
        cart->lines[i] = cart->lines[i + 1];
    cart->count--;
}

void printCart(const Cart *cart, const Item *item)
{
    if (cart->count == 0)
    {
        puts("Keranjang kosong.");
        return;
    }

    printf("\n%-3s %-7s %-29s %6s %11s %14s\n", "No", "Kode", "Nama", "Qty", "Harga", "Subtotal");
    print_line('-', 75);
    for (int i = 0; i < cart->count; i++)
    {
        const Item *it = &item[cart->lines[i].idx_item];
        int qty = cart->lines[i].qty;
        printf("%-3d %-7s %-29s %6d %11s %14s\n", i + 1, it->kode, it->nama, qty,
               rupiah(it->harga).teks, rupiah((long long)it->harga * qty).teks);
    }
    print_line('-', 75);
    printf("Total belanja : Rp%s\n", rupiah(calc_subtotal(cart, item)).teks);
}

void editCart(Cart *cart, const Item *item)
{
    printCart(cart, item);
    if (cart->count == 0)
        return;

    int no = (int)read_number("\nNomor baris yang diubah (0 = kembali): ", cart->count);
    if (no == 0)
        return;
    if (no == -1)
    {
        puts("Nomor baris tidak ada.");
        return;
    }

    LineItem *line = &cart->lines[no - 1];
    const Item *it = &item[line->idx_item];
    printf("%s, stok %d\n", it->nama, it->stok);
    int qty = (int)read_number("Qty baru (0 = hapus): ", it->stok);
    if (qty == -1)
    {
        puts("Qty tidak valid atau melebihi stok.");
    }
    else if (qty == 0)
    {
        removeCartLine(cart, no - 1);
        puts("Baris dihapus dari keranjang.");
    }
    else
    {
        line->qty = qty;
        puts("Qty diperbarui.");
    }
}

// ====== CHECKOUT ======

void printStruk(const Cart *cart, const Item *item, long long total, long long bayar)
{
    puts("\n======== Warung Sejahtera ========");
    for (int i = 0; i < cart->count; i++)
    {
        const Item *it = &item[cart->lines[i].idx_item];
        int qty = cart->lines[i].qty;
        char kiri[40];
        snprintf(kiri, sizeof kiri, "  %d x %s", qty, rupiah(it->harga).teks);
        printf("%s\n%-20s%14s\n", it->nama, kiri, rupiah((long long)it->harga * qty).teks);
    }
    print_line('-', 34);
    printf("%-10s%24s\n", "TOTAL", rupiah(total).teks);
    printf("%-10s%24s\n", "BAYAR", rupiah(bayar).teks);
    printf("%-10s%24s\n", "KEMBALIAN", rupiah(bayar - total).teks);
    print_line('=', 34);
}

void checkout(Cart *cart, Item *item, Report *rep)
{
    printCart(cart, item);
    if (cart->count == 0)
        return;

    long long total = calc_subtotal(cart, item);
    long long bayar = read_number("Bayar (tunai, tanpa titik): Rp", MAX_BAYAR);
    if (bayar == -1)
    {
        puts("Tulis angkanya saja, misalnya 50000.");
        return;
    }
    if (bayar < total)
    {
        printf("Pembayaran kurang Rp%s.\n", rupiah(total - bayar).teks);
        return;
    }

    printStruk(cart, item, total, bayar);
    for (int i = 0; i < cart->count; i++)
    {
        int idx = cart->lines[i].idx_item;
        int qty = cart->lines[i].qty;
        item[idx].stok -= qty;
        rep->terjual[idx] += qty;
        rep->pendapatan[idx] += (long long)item[idx].harga * qty;
    }
    rep->transaksi++;
    rep->omzet += total;
    cart->count = 0;
}

void printReport(const Report *rep, const Item *item, int n)
{
    puts("Laporan sejak program dijalankan");
    printf("Jumlah transaksi : %d\n", rep->transaksi);
    printf("Omzet            : Rp%s\n", rupiah(rep->omzet).teks);
    if (rep->transaksi == 0)
        return;

    printf("\n%-7s %-29s %7s %14s %6s\n", "Kode", "Nama", "Terjual", "Pendapatan", "Sisa");
    print_line('-', 67);
    for (int i = 0; i < n; i++)
    {
        if (rep->terjual[i] > 0)
            printf("%-7s %-29s %7d %14s %6d\n", item[i].kode, item[i].nama, rep->terjual[i],
                   rupiah(rep->pendapatan[i]).teks, item[i].stok);
    }
    print_line('-', 67);
}

// ====== ADMIN ======

void adminAddItem(Item *item, int *n)
{
    if (*n == MAX_ITEMS)
    {
        puts("Katalog penuh.");
        return;
    }

    Item baru = {0};
    if (!read_text("Nama barang: ", baru.nama, sizeof baru.nama) ||
        !read_text("Kategori: ", baru.kategori, sizeof baru.kategori))
    {
        puts("Nama dan kategori tidak boleh kosong.");
        return;
    }
    baru.harga = (int)read_number("Harga: Rp", MAX_HARGA);
    if (baru.harga <= 0)
    {
        puts("Harga tidak valid.");
        return;
    }
    baru.stok = (int)read_number("Stok awal: ", MAX_STOK);
    if (baru.stok < 0)
    {
        puts("Stok tidak valid.");
        return;
    }

    snprintf(baru.kode, sizeof baru.kode, "BRG%03d", *n + 1);
    item[(*n)++] = baru;
    printf("Barang %s ditambahkan.\n", baru.kode);
}

void adminChangePrice(Item *item, int n)
{
    int idx = askItemIndex(item, n);
    if (idx == -1)
        return;

    int harga = (int)read_number("Harga baru: Rp", MAX_HARGA);
    if (harga <= 0)
    {
        puts("Harga tidak valid.");
        return;
    }
    item[idx].harga = harga;
    puts("Harga diperbarui.");
}

void adminRestock(Item *item, int n)
{
    int idx = askItemIndex(item, n);
    if (idx == -1)
        return;

    int tambah = (int)read_number("Tambah stok: ", MAX_STOK - item[idx].stok);
    if (tambah <= 0)
    {
        printf("Jumlah tidak valid. Stok paling banyak %d.\n", MAX_STOK);
        return;
    }
    item[idx].stok += tambah;
    printf("Stok %s sekarang %d.\n", item[idx].nama, item[idx].stok);
}

void adminMenu(Item *item, int *n)
{
    puts("1. Tambah barang baru");
    puts("2. Ubah harga");
    puts("3. Restock");
    puts("0. Kembali");
    switch (read_number("Pilih: ", 3))
    {
    case 1:
        adminAddItem(item, n);
        break;
    case 2:
        adminChangePrice(item, *n);
        break;
    case 3:
        adminRestock(item, *n);
        break;
    case 0:
        break;
    default:
        puts("Pilihan tidak ada.");
    }
}

int main(void)
{
    Cart cart = {0};
    Report report = {0};

    for (;;)
    {
        int opsi = pilihOpsi();
        clear_screen();
        switch (opsi)
        {
        case 1:
            printCatalog(items, n_items);
            break;
        case 2:
            searchItems(items, n_items);
            break;
        case 3:
            cashierAddItem(&cart, items, n_items);
            break;
        case 4:
            editCart(&cart, items);
            break;
        case 5:
            checkout(&cart, items, &report);
            break;
        case 6:
            printReport(&report, items, n_items);
            break;
        case 7:
            adminMenu(items, &n_items);
            break;
        case 0:
            puts("Keluar Aplikasi...");
            return 0;
        default:
            puts("Input tidak valid, silakan pilih ulang!");
        }
        puts("");
    }
}
