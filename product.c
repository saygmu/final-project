/* product.c：商品目錄與每個商品的批次（PRICE、PROMO、QUERY、REPORT 也在這裡） */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

/* 把整間店設成剛開張的樣子 */
void store_init(store *s) {
    s->product_head = NULL;
    s->cart_head = NULL;
    s->has_promo = 0;
    s->promo_a[0] = '\0';
    s->promo_n = 0;
    s->promo_b[0] = '\0';
    s->promo_p = 0;
    s->revenue = 0;
    s->cogs = 0;
    s->gift_cost = 0;
    s->next_batch_id = 1;
}

/* 用 ID 找商品，找不到回傳 NULL */
product *find_product(store *s, char *id) {
    product *p = s->product_head;
    while (p != NULL) {
        if (strcmp(p->id, id) == 0) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

/* 找商品；沒有就建一個新的（還沒定價、沒有批次），插在依 ID 排序的正確位置 */
product *get_or_create_product(store *s, char *id, char *name) {
    product *p = find_product(s, id);
    if (p != NULL) {
        return p;
    }

    product *new_product = malloc(sizeof(product));
    if (new_product == NULL) {
        exit(1);
    }
    strcpy(new_product->id, id);
    strcpy(new_product->name, name);
    new_product->price = -1;
    new_product->sold = 0;
    new_product->batch_head = NULL;
    new_product->batch_tail = NULL;
    new_product->next = NULL;

    /* 找插入位置：prev 停在「最後一個 ID 比新商品小」的節點 */
    product *prev = NULL;
    product *cur = s->product_head;
    while (cur != NULL && strcmp(cur->id, id) < 0) {
        prev = cur;
        cur = cur->next;
    }
    new_product->next = cur;
    if (prev == NULL) {
        s->product_head = new_product;   /* 插在最前面 */
    } else {
        prev->next = new_product;
    }
    return new_product;
}

/* 在商品的批次串列尾端加一個新批次（最新的放最後） */
void add_batch(product *p, int batch_id, int qty, int unit_cost) {
    batch *b = malloc(sizeof(batch));
    if (b == NULL) {
        exit(1);
    }
    b->id = batch_id;
    b->qty = qty;
    b->unit_cost = unit_cost;
    b->next = NULL;

    if (p->batch_tail == NULL) {
        p->batch_head = b;               /* 原本沒有批次 */
    } else {
        p->batch_tail->next = b;
    }
    p->batch_tail = b;
}

/* 這個商品目前總共還有幾個 */
int product_stock(product *p) {
    int total = 0;
    batch *b = p->batch_head;
    while (b != NULL) {
        total += b->qty;
        b = b->next;
    }
    return total;
}

/* 拿掉並 free 最舊的那個批次（用完的批次要馬上刪） */
static void remove_first_batch(product *p) {
    batch *b = p->batch_head;
    if (b == NULL) {
        return;
    }
    p->batch_head = b->next;
    if (p->batch_head == NULL) {
        p->batch_tail = NULL;            /* 刪掉的是唯一一個批次 */
    }
    free(b);
}

/* 依 FIFO 從最舊的批次開始拿 qty 個，回傳這些貨的總成本。
   呼叫前要先確定庫存夠。 */
int take_from_batches(product *p, int qty) {
    int cost = 0;
    while (qty > 0) {
        batch *b = p->batch_head;
        int take = qty;
        if (take > b->qty) {
            take = b->qty;               /* 這個批次不夠，先全部拿走 */
        }
        cost += take * b->unit_cost;
        b->qty -= take;
        qty -= take;
        if (b->qty == 0) {
            remove_first_batch(p);
        }
    }
    return cost;
}

/* free 所有商品和它們的批次（先 free 裡面的批次，再 free 商品） */
void free_all_products(store *s) {
    product *p = s->product_head;
    while (p != NULL) {
        product *next_product = p->next;
        while (p->batch_head != NULL) {
            remove_first_batch(p);
        }
        free(p);
        p = next_product;
        p = next_product;
    }
    s->product_head = NULL;
}

/* PRICE <pid> <price> */
void do_price(store *s, char *id, int price) {
    product *p = find_product(s, id);
    if (p == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }
    p->price = price;
    printf("OK PRICE %s %d\n", id, price);
}

/* PROMO <A> <N> <B> <P>：新的促銷直接蓋掉舊的 */
void do_promo(store *s, char *a, int n, char *b, int p) {
    s->has_promo = 1;
    strcpy(s->promo_a, a);
    s->promo_n = n;
    strcpy(s->promo_b, b);
    s->promo_p = p;
    printf("OK PROMO\n");
}

/* QUERY <pid> */
void do_query(store *s, char *id) {
    product *p = find_product(s, id);
    if (p == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }

    printf("QUERY %s %s price=", p->id, p->name);
    if (p->price < 0) {
        printf("none");
    } else {
        printf("%d", p->price);
    }
    printf(" stock=%d\n", product_stock(p));

    batch *b = p->batch_head;
    while (b != NULL) {
        printf("  #%d qty=%d cost=%d\n", b->id, b->qty, b->unit_cost);
        b = b->next;
    }
}

/* TOP <n> 列出 n 個銷量最高的商品 (*/
void do_top(store *s, int n) {
    product *p = s->product_head;
    if (p == NULL) {
        printf("TOP none\n");
        return;
    }
    int valid = 0;
    while (p != NULL) {
        if (p->sold > 0) valid++;
        p = p->next;
    }

    if (valid == 0) {
        printf("TOP none\n");
        return;
    }

    p = s->product_head;
    product **top_list = malloc(valid * sizeof(product*));
    int ind = 0;
    while (p != NULL) {
        if (p->sold > 0) top_list[ind++] = p;
        p = p->next;
    }

    for (int i = 1; i < valid; i++) {
        product *cur = top_list[i];
        int j = i - 1;
        while (j >= 0 && cur->sold > top_list[j]->sold) {
            top_list[j + 1] = top_list[j];
            j--;
        }
        top_list[j + 1] = cur;
    }

    printf("TOP\n");
    for (int i = 0; i < n && i < valid; i++) {
        printf("  %d %s %d\n", i + 1, top_list[i]->id, top_list[i]->sold);
    }
    free(top_list);
    return;
}

/* REPORT：只列有庫存的商品，再印累計的數字 */
void do_report(store *s) {
    printf("REPORT\n");
    product *p = s->product_head;
    while (p != NULL) {
        int stock = product_stock(p);
        if (stock > 0) {
            int value = 0;
            batch *b = p->batch_head;
            while (b != NULL) {
                value += b->qty * b->unit_cost;
                b = b->next;
            }
            printf("  %s stock=%d value=%d\n", p->id, stock, value);
        }
        p = p->next;
    }
    printf("REVENUE %d\n", s->revenue);
    printf("COGS %d\n", s->cogs);
    printf("GIFTCOST %d\n", s->gift_cost);
    printf("PROFIT %d\n", s->revenue - s->cogs - s->gift_cost);
}
