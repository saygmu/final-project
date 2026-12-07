/* cart.c：購物車（CART、ADD），以及關閉／清掉購物車 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

/* 用 ID 找還開著的購物車，找不到回傳 NULL */
cart *find_cart(store *s, char *id) {
    cart *c = s->cart_head;
    while (c != NULL) {
        if (strcmp(c->id, id) == 0) {
            return c;
        }
        c = c->next;
    }
    return NULL;
}

/* CART <cid>：開一台空的購物車（題目保證不會跟開著的車撞名） */
void do_cart(store *s, char *id) {
    cart *c = malloc(sizeof(cart));
    if (c == NULL) {
        exit(1);
    }
    strcpy(c->id, id);
    c->item_head = NULL;
    c->next = s->cart_head;              /* 購物車的順序不重要，直接插在最前面 */
    s->cart_head = c;
    c->coupon = 0, c->coupon_min = 0, c->coupon_off = 0;
    printf("OK CART %s\n", id);
}

/* ADD <cid> <pid> <qty>：先檢查車、再檢查商品；同一個商品的數量要累加 */
void do_add(store *s, char *cart_id, char *product_id, int qty) {
    cart *c = find_cart(s, cart_id);
    if (c == NULL) {
        printf("ERR NO_CART\n");
        return;
    }
    if (find_product(s, product_id) == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }

    /* 找這個商品在車裡的位置（車裡的項目依商品 ID 排序） */
    cart_item *prev = NULL;
    cart_item *cur = c->item_head;
    while (cur != NULL && strcmp(cur->product_id, product_id) < 0) {
        prev = cur;
        cur = cur->next;
    }

    if (cur != NULL && strcmp(cur->product_id, product_id) == 0) {
        cur->qty += qty;                 /* 已經在車裡：加數量 */
        printf("OK ADD %s %s %d\n", cart_id, product_id, cur->qty);
        return;
    }

    cart_item *item = malloc(sizeof(cart_item));
    if (item == NULL) {
        exit(1);
    }
    strcpy(item->product_id, product_id);
    item->qty = qty;
    item->next = cur;
    if (prev == NULL) {
        c->item_head = item;
    } else {
        prev->next = item;
    }
    printf("OK ADD %s %s %d\n", cart_id, product_id, item->qty);
}

/* SHOW <cid> 顯示目前購物車的內容 */
void do_show(store *s, char *cart_id) {
    cart *c = find_cart(s, cart_id);
    if (c == NULL) {
        printf("ERR NO_CART\n");
        return;
    }

    cart_item *item = c->item_head;
    while (item != NULL) {
        product *p = find_product(s, item->product_id);
        if (p->price < 0) {
            printf("ERR NO_PRICE\n");
            return;
        }
        item = item->next;
    }

    printf("CART PREVIEW %s\n", c->id);
    int total = 0;
    item = c->item_head;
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

    printf("ESTIMATED TOTAL %d\n", total);

    int gift_count = total / 1000;
    printf("EXPECTED %d GIFT(S)\n", gift_count);
    return;
}

/* 這台車裡某個商品有幾個（沒有就是 0） */
int cart_qty_of(cart *c, char *product_id) {
    cart_item *item = c->item_head;
    while (item != NULL) {
        if (strcmp(item->product_id, product_id) == 0) {
            return item->qty;
        }
        item = item->next;
    }
    return 0;
}

/* REMOVE <cid> <pid> 把購物車的對應商品移除*/
void do_remove(store *s, char *cart_id, char *product_id) {
    cart *c = find_cart(s, cart_id);
    if (c == NULL) {
        printf("ERR NO_CART\n");
        return;
    }

    product *p = find_product(s, product_id);
    if (p == NULL) {
        printf("ERR NOT_IN_CART\n");
        return;
    }

    cart_item *item = c->item_head;
    if (item == NULL) {
        printf("ERR NOT_IN_CART\n");
        return;
    }
    if (strcmp(item->product_id, product_id) == 0) {
        c->item_head = item->next;
        free(item);
        printf("OK REMOVE %s %s\n", cart_id, product_id);
        return;
    }
    while (item->next != NULL) {
        if (strcmp(item->next->product_id, product_id) == 0) {
            cart_item *x = item->next;
            item->next = item->next->next;
            free(x);
            printf("OK REMOVE %s %s\n", cart_id, product_id);
            return;
        }
        item = item->next;
    }
    printf("ERR NOT_IN_CART\n");
    return;
}

/* 把一台車從串列拿掉，並 free 它和裡面所有項目（結帳後用） */
void remove_cart(store *s, cart *c) {
    if (s->cart_head == c) {
        s->cart_head = c->next;
    } else {
        cart *prev = s->cart_head;
        while (prev->next != c) {
            prev = prev->next;
        }
        prev->next = c->next;
    }

    cart_item *item = c->item_head;
    while (item != NULL) {
        cart_item *next_item = item->next;
        free(item);
        item = next_item;
    }
    free(c);
}

/* 關掉所有購物車（LOAD 和 QUIT 用） */
void free_all_carts(store *s) {
    while (s->cart_head != NULL) {
        remove_cart(s, s->cart_head);
    }
}
