#ifndef STORE_H
#define STORE_H

/* 長度上限：ID 最多 15 字、名稱最多 31 字、每行最多 128 字（多留一點空間） */
#define ID_SIZE 16
#define NAME_SIZE 32
#define LINE_SIZE 256

/* ---------- 資料型別 ---------- */

/* 一個批次：同一次進貨、同一個成本 */
typedef struct batch {
    int id;                 /* 全系統共用的批次編號 */
    int qty;                /* 這個批次還剩幾個 */
    int unit_cost;          /* 這個批次每個的成本 */
    struct batch *next;     /* 下一個（比較新的）批次 */
} batch;

/* 一個商品：底下掛一串批次，最舊的在最前面（FIFO） */
typedef struct product {
    char id[ID_SIZE];
    char name[NAME_SIZE];
    int price;              /* 售價；-1 代表還沒定價 */
    int sold;
    batch *batch_head;      /* 最舊的批次 */
    batch *batch_tail;      /* 最新的批次，新進貨接在這後面 */
    struct product *next;   /* 下一個商品（依 ID 由小到大排） */
} product;

/* 購物車裡的一項：某個商品買幾個 */
typedef struct cart_item {
    char product_id[ID_SIZE];
    int qty;
    struct cart_item *next; /* 依商品 ID 由小到大排 */
} cart_item;

/* 一台購物車（只存還開著的；結帳後就刪掉） */
typedef struct cart {
    char id[ID_SIZE];
    cart_item *item_head;
    struct cart *next;
    int coupon;
    int coupon_min;
    int coupon_off;
} cart;

/* 整間店的所有資料，集中在一個 struct 裡，傳指標給各個函式 */
typedef struct store {
    product *product_head;  /* 商品目錄（依 ID 排序） */
    cart *cart_head;        /* 還開著的購物車 */

    int has_promo;          /* 1 = 有促銷，0 = 沒有 */
    char promo_a[ID_SIZE];  /* 買滿 promo_n 個 promo_a ... */
    int promo_n;
    char promo_b[ID_SIZE];  /* ... promo_b 打 promo_p 折（百分比） */
    int promo_p;

    int revenue;            /* 累計營收 */
    int cogs;               /* 累計銷貨成本 */
    int gift_cost;          /* 累計贈品成本 */
    int next_batch_id;      /* 下一次進貨要用的批次編號 */
} store;

/* ---------- product.c：商品與批次 ---------- */
void store_init(store *s);
product *find_product(store *s, char *id);
product *get_or_create_product(store *s, char *id, char *name);
void add_batch(product *p, int batch_id, int qty, int unit_cost);
int product_stock(product *p);
int take_from_batches(product *p, int qty);
void free_all_products(store *s);
void do_price(store *s, char *id, int price);
void do_promo(store *s, char *a, int n, char *b, int p);
void do_query(store *s, char *id);
void do_top(store *s, int n);
void do_report(store *s);

/* ---------- cart.c：購物車 ---------- */
cart *find_cart(store *s, char *id);
void do_cart(store *s, char *id);
void do_add(store *s, char *cart_id, char *product_id, int qty);
void do_show(store *s, char *cart_id);
void do_remove(store *s, char *cart_id, char *product_id);
int cart_qty_of(cart *c, char *product_id);
void remove_cart(store *s, cart *c);
void free_all_carts(store *s);

/* ---------- checkout.c：結帳 ---------- */
int promo_applies(store *s, cart *c, char *product_id);
void do_coupon(store *s, char *cart_id, int min, int off);
void do_checkout(store *s, char *cart_id);

/* ---------- file_io.c：讀寫檔案 ---------- */
void do_import(store *s, char *filename);
void do_save(store *s, char *filename);
void do_load(store *s, char *filename);

#endif
