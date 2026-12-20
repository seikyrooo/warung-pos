#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define MAX_ITEMS 200
#define MAX_CART_LINES 50

typedef struct
{
    char kode[8];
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

Cart cart = {.count = 0};

// Utils
void clear_input_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void clear_screen(void) {
#ifdef _WIN32
    system("cls");           // Windows
#else
    printf("\033[2J\033[H"); // Unix-like: clear layar + pindah cursor ke (1,1)
    fflush(stdout);
#endif
}

int pilihOpsi()
{
    int opsi;
    printf("===== MiniPOS Warung Sejahtera =====\n");
    printf("1. Lihat Katalog\n");
    printf("2. Cari/Filter Barang\n");
    printf("3. Tambah ke Keranjang\n");
    printf("4. Lihat/Edit Keranjang\n");
    printf("5. Checkout (Hitung & Cetak Struk)\n");
    printf("6. Laporan Harian\n");
    printf("7. Admin (Tambah/Update/Restock) [opsional]\n");
    printf("0. Keluar\n");
    printf("Pilih: ");
    
    if (scanf("%d", &opsi) != 1)
    {
        clear_input_buffer();
        opsi = -1;
    }
    
    return opsi;
}

int calc_subtotal(const Cart *cart, const Item *item) {
    int sum = 0;
    for (int i=0; i < cart->count ; i++) {
        int idx = cart->lines[i].idx_item;
        sum += item[idx].harga * cart->lines[i].qty;
    }
    return sum;
}

void printCatalog(const Item *item, int n)
{

    puts("\nLihat Katalog");
    puts("\nKode    Nama                      Kategori        Harga   Stok");
    puts("----------------------------------------------------------------");
    for (int i = 0; i < n; i++)
    {
        printf("%-7s %-25s %-14s %6d %6d\n",
               item[i].kode, item[i].nama, item[i].kategori, item[i].harga, item[i].stok);
    }
    puts("----------------------------------------------------------------");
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

int addToCart(Cart *cart, int idx_item, int qty, const Item *item)
{

    if(qty <= 0) return 0;
    if(idx_item < 0) return 0;
    if(cart->count >= MAX_CART_LINES) return 0;
    

    // cek stok
    if (qty > item[idx_item].stok) return 0;

    // Jika sudah ada di cart, tambahkan qty
    for (int i = 0; i < cart->count; i++) {
        if (cart->lines[i].idx_item == idx_item) {
            int new_qty = cart->lines[i].qty + qty; 
            if (new_qty > item[idx_item].stok) return 0;
            cart->lines[i].qty = new_qty;
            return 1;
        }
    }

    // jika belum ada maka buat baru
    cart->lines[cart->count].idx_item = idx_item;
    cart->lines[cart->count].qty = qty;
    cart->count++;
    return 1;
}

void printCart(Cart *cart, Item *item) {
    puts("\nKeranjang:");
    puts("Kode    Nama                      Qty   Harga   Subtotal");
    puts("--------------------------------------------------------");
    for (int i = 0; i < cart->count; i++) {
        int idx = cart->lines[i].idx_item;
        int qty = cart->lines[i].qty;
        int sub = item[idx].harga * qty;
        printf("%-7s %-25s %4d %7d %9d\n",
            item[idx].kode, item[idx].nama, qty,item[idx].harga, sub);
    }
    puts("--------------------------------------------------------");
    printf("\nTotal belanja : Rp. %d\n", calc_subtotal(cart, item));
}

int checkout(Cart *cart, Item *item) {
    if (cart->count == 0) {puts("Keranjang kosong."); return 0;}
    int subtotal = calc_subtotal(cart, item);
    // proses diskon jika ada
    int total = subtotal;

    // printf("\nTotal belanja : Rp. %d\n", total);
    printf("Bayar (tunai):");
    int bayar;
    if (scanf("%d", &bayar) != 1 || bayar < total) {puts("Pembayaran tidak cukup / Input invalid"); clear_input_buffer();return 0;}

    int kembalian = bayar - total;

    // Kurangi stok & cetak struk
    puts("\n====== STRUK ======");
    puts("Kode    Nama                      Qty   Harga   Subtotal");
    puts("--------------------------------------------------------");
    for (int i=0; i < cart->count; i++) {
        int idx = cart->lines[i].idx_item;
        int qty = cart->lines[i].qty;
        int sub = item[idx].harga * qty;

        printf("%-7s %-25s %4d %7d %9d\n",
            item[idx].kode,item[idx].nama, qty, item[idx].harga, sub);

        // kurangi stok
        item[idx].stok -= qty;
    }

    puts("--------------------------------------------------------");
    printf("TOTAL     : %d\n", total);
    printf("BAYAR     : %d\n", bayar);
    printf("KEMBALIAN : %d\n", kembalian);
    puts("===================\n");

    // kosongkan keranjang
    cart->count = 0;
}

// Main
int main(void)
{

    for (;;)
    {
        switch (pilihOpsi())
        {
            case 1: // Lihat Katalog
                clear_screen();
                printCatalog(items, n_items);

                break;
            case 2: // Cari/Filter Barang (masih by kode barang saja)
                clear_screen();
                char kode2[8];
                printf("Masukan kode barang (contoh BRG01): ");
                if (scanf("%7s", kode2) != 1) {puts("Input tidak valid"); clear_input_buffer();break;};
                int idx2 = findItemByCode(items, n_items, kode2);
                if (idx2 == -1)
                    puts("Data tidak ditemukan");
                else
                {
                    puts("Ditemukan :");
                    printf("%s - %s | Harga %d | Stok %d\n",
                        items[idx2].kode, items[idx2].nama, items[idx2].harga, items[idx2].stok);
                }
                break;
            case 3: // Tambah ke Keranjang
                clear_screen();
                char kode3[8];
                int qty;
                printf("Masukan Kode Barang dan QTY : ");
                if (scanf("%7s %d", kode3, &qty) != 2) {puts("Input tidak valid"); clear_input_buffer();break;}

                int idx3 = findItemByCode(items, n_items, kode3);
                if (idx3 == -1){puts("Kode tidak ditemukan"); break;};

                if (addToCart(&cart, idx3, qty, items) != 1) {
                    puts("Gagal menambah (qty <= 0 / stok kurang / cart penuh).");
                }else {
                    puts("Berhasil ditambahkan ke keranjang");
                }
                break;
            case 4: // Lihat/Edit Keranjang
                clear_screen();

                printCart(&cart, items);

                // TODO : fitur edit/hapus baris
                break;
            case 5: // Checkout (Hitung & Cetak Struk)
                clear_screen();
                printCart(&cart, items);
                checkout(&cart, items);
                break;
            case 6: // Laporan Harian
                clear_screen();
                puts("Feature Coming Soon");
                break;
            case 7: // Admin (Tambah/Update/Restock)
                clear_screen();
                puts("Feature Coming Soon");
                break;
            case 0: // Keluar
                puts("\nKeluar Aplikasi...\n");
                return 0;
                break;
            default:
                clear_screen();
                puts("\nInput tidak valid, Silahkan pilih ulang!\n");
                continue;
        }
        puts("");
    }
}
