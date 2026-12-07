/* checkout.c：結帳。照規格 3.1 的五個步驟：檢查 → 算價 → 扣庫存 → 贈品 → 累計 */
#include <stdio.h>
#include <string.h>
#include "store.h"

/* 步驟 1：依商品 ID 順序檢查每一項。全部沒問題回傳 1；
   有錯就印出第一個錯誤並回傳 0（這時候什麼都還沒改） */
int check_cart(store *s, cart *c) {
    cart_item *item = c->item_head;
    while (item != NULL) {
        product *p = find_product(s, item->product_id);
        if (p->price < 0) {
            printf("ERR NO_PRICE\n");
            return 0;
        }
        if (product_stock(p) < item->qty) {
            printf("ERR INSUFFICIENT %s\n", item->product_id);
            return 0;
        }
        item = item->next;
    }
    return 1;
}


void do_coupon(store *s, char *cart_id, int min, int off) {
    cart *c = find_cart(s, cart_id);
    if (c == NULL) {
        printf("ERR NO_CART\n");
        return;
    }
    if (min <= 0 || off <= 0 || min < off) {
        printf("ERR BAD_COUPON\n");
        return;
    }
    c->coupon = 1;
    c->coupon_min = min;
    c->coupon_off = off;
    printf("OK COUPON %s %d %d\n", c->id, min, off);
    return;
}

/* 這一行要不要打折：是促銷的 B 商品，而且車裡的 A 至少有 N 個 */
int promo_applies(store *s, cart *c, char *product_id) {
    if (s->has_promo == 0) {
        return 0;
    }
    if (strcmp(product_id, s->promo_b) != 0) {
        return 0;
    }
    if (cart_qty_of(c, s->promo_a) < s->promo_n) {
        return 0;
    }
    return 1;
}

/* 挑一個贈品：有定價、有庫存，「售價 − 最舊批次成本」最小；同分選 ID 小的。
   沒有可以選的就回傳 NULL */
static product *choose_gift(store *s) {
    product *best = NULL;
    int best_margin = 0;
    product *p = s->product_head;
    while (p != NULL) {
        if (p->price >= 0 && p->batch_head != NULL) {
            int margin = p->price - p->batch_head->unit_cost;
            /* 商品已經依 ID 排好，用「<」就會在同分時留下 ID 比較小的 */
            if (best == NULL || margin < best_margin) {
                best = p;
                best_margin = margin;
            }
        }
        p = p->next;
    }
    return best;
}

/* CHECKOUT <cid> */
void do_checkout(store *s, char *cart_id) {
    cart *c = find_cart(s, cart_id);
    if (c == NULL) {
        printf("ERR NO_CART\n");
        return;
    }

    /* 1. 檢查：有錯的話，車照樣關掉，其他什麼都不改 */
    if (check_cart(s, c) == 0) {
        remove_cart(s, c);
        return;
    }

    /* 2. 算價，同時印出每一行 */
    printf("RECEIPT %s\n", c->id);
    int total = 0;
    cart_item *item = c->item_head;
    while (item != NULL) {
        product *p = find_product(s, item->product_id);
        int percent = 100;
        if (promo_applies(s, c, item->product_id)) {
            percent = s->promo_p;
        }
        int subtotal = (p->price * item->qty * percent + 50) / 100;
        total += subtotal;

        if (percent == 100) {
            printf("  %s x%d @%d = %d\n", p->id, item->qty, p->price, subtotal);
        } else {
            printf("  %s x%d @%d *%d%% = %d\n", p->id, item->qty, p->price, percent, subtotal);
        }
        item = item->next;
    }

    if (c->coupon) {
        if (total < c->coupon_min) {
            printf("  COUPON need %d more\n", c->coupon_min - total);
        }
        else {
            int off = (total / c->coupon_min) * c->coupon_off;
            total -= off;
            printf("  COUPON -%d\n", off);
        }
    }

    /* 3. 依 FIFO 扣庫存，算出成本 */
    int cost = 0;
    item = c->item_head;
    while (item != NULL) {
        product *p = find_product(s, item->product_id);
        cost += take_from_batches(p, item->qty);
        p->sold += item->qty;
        item = item->next;
    }
    printf("TOTAL %d\n", total);
    printf("COST %d\n", cost);

    /* 4. 贈品：每滿 1000 元送 1 個，每一個都重新挑 */
    int gift_count = total / 1000;
    int given = 0;
    int gift_cost = 0;
    while (given < gift_count) {
        product *g = choose_gift(s);
        if (g == NULL) {
            break;                       /* 沒有能送的了 */
        }
        int unit_cost = g->batch_head->unit_cost;
        gift_cost += take_from_batches(g, 1);
        printf("GIFT %s @%d\n", g->id, unit_cost);
        given++;
    }
    if (given == 0) {
        printf("GIFT none\n");
    }
    if (given < gift_count) {
        printf("GIFT_SHORT %d\n", gift_count - given);
    }

    /* 5. 累計 */
    printf("PROFIT %d\n", total - cost - gift_cost);
    s->revenue += total;
    s->cogs += cost;
    s->gift_cost += gift_cost;

    remove_cart(s, c);
}
