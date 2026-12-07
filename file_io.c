/* file_io.c：跟檔案有關的指令：IMPORT、SAVE、LOAD */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

/* fgets 會把換行留在字串最後，把它（和 Windows 的 \r）去掉 */
static void remove_newline(char *line) {
    int len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
        line[len - 1] = '\0';
        len--;
    }
}

/* IMPORT <file>：每一行是 <pid>###<name>@@@<qty>&&&<unit_cost>，一行一個批次 */
void do_import(store *s, char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    char line[LINE_SIZE];
    int count = 0;
    while (fgets(line, sizeof(line), fp) != NULL) {
        remove_newline(line);
        if (line[0] == '\0') {
            continue;                    /* 保險起見，跳過空行 */
        }

        /* 找三個分隔符號的位置 */
        char *sep1 = strstr(line, "###");
        char *sep2 = strstr(line, "@@@");
        char *sep3 = strstr(line, "&&&");
        if (sep1 == NULL || sep2 == NULL || sep3 == NULL) {
            continue;
        }

        /* 在分隔符號的位置放 '\0'，一行就被切成好幾個字串：
           line 是 pid、sep1 + 3 是名稱、sep2 + 3 是數量、sep3 + 3 是成本 */
        *sep1 = '\0';
        *sep2 = '\0';
        *sep3 = '\0';
        char *id = line;
        char *name = sep1 + 3;
        int qty = atoi(sep2 + 3);        /* atoi：把數字字串轉成 int */
        int unit_cost = atoi(sep3 + 3);

        product *p = get_or_create_product(s, id, name);
        add_batch(p, s->next_batch_id, qty, unit_cost);
        s->next_batch_id++;
        count++;
    }
    fclose(fp);
    printf("OK IMPORT %d\n", count);
}

/* SAVE <file>：照附錄 A 的格式寫出所有資料（不含購物車） */
void do_save(store *s, char *filename) {
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    fprintf(fp, "NEXT_BATCH %d\n", s->next_batch_id);

    /* 商品：先數有幾個，再一個一個寫 */
    int product_count = 0;
    product *p = s->product_head;
    while (p != NULL) {
        product_count++;
        p = p->next;
    }
    fprintf(fp, "PRODUCTS %d\n", product_count);
    p = s->product_head;
    while (p != NULL) {
        fprintf(fp, "%s %d\n", p->id, p->price);
        fprintf(fp, "%s\n", p->name);
        p = p->next;
    }

    /* 促銷 */
    fprintf(fp, "PROMO %d\n", s->has_promo);
    if (s->has_promo) {
        fprintf(fp, "%s %d %s %d\n", s->promo_a, s->promo_n, s->promo_b, s->promo_p);
    }

    /* 累計 */
    fprintf(fp, "TOTALS %d %d %d\n", s->revenue, s->cogs, s->gift_cost);

    /* 批次：先數全部有幾個，再依商品順序、FIFO 順序寫 */
    int batch_count = 0;
    p = s->product_head;
    while (p != NULL) {
        batch *b = p->batch_head;
        while (b != NULL) {
            batch_count++;
            b = b->next;
        }
        p = p->next;
    }
    fprintf(fp, "BATCHES %d\n", batch_count);
    p = s->product_head;
    while (p != NULL) {
        batch *b = p->batch_head;
        while (b != NULL) {
            fprintf(fp, "%s %d %d %d\n", p->id, b->id, b->qty, b->unit_cost);
            b = b->next;
        }
        p = p->next;
    }

    fclose(fp);
    printf("OK SAVE\n");
}

/* LOAD <file>：用檔案裡的資料取代現在的全部資料，並關掉所有購物車。
   題目保證檔案內容一定完整正確，唯一可能的錯是打不開。 */
void do_load(store *s, char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");     /* 打不開：什麼都不改 */
        return;
    }

    /* 清空現在的資料 */
    free_all_carts(s);
    free_all_products(s);
    store_init(s);

    char line[LINE_SIZE];
    char id[ID_SIZE];
    int count;

    /* sscanf 跟 scanf 一樣，只是從字串讀，不是從鍵盤讀 */
    fgets(line, sizeof(line), fp);
    sscanf(line, "NEXT_BATCH %d", &s->next_batch_id);

    /* 商品：每個商品兩行，第一行 ID 和價錢，第二行是完整名稱（可能有空白） */
    fgets(line, sizeof(line), fp);
    sscanf(line, "PRODUCTS %d", &count);
    for (int i = 0; i < count; i++) {
        int price;
        fgets(line, sizeof(line), fp);
        sscanf(line, "%15s %d", id, &price);

        char name[LINE_SIZE];
        fgets(name, sizeof(name), fp);
        remove_newline(name);

        product *p = get_or_create_product(s, id, name);
        p->price = price;
    }

    /* 促銷 */
    fgets(line, sizeof(line), fp);
    sscanf(line, "PROMO %d", &s->has_promo);
    if (s->has_promo) {
        fgets(line, sizeof(line), fp);
        sscanf(line, "%15s %d %15s %d", s->promo_a, &s->promo_n, s->promo_b, &s->promo_p);
    }

    /* 累計 */
    fgets(line, sizeof(line), fp);
    sscanf(line, "TOTALS %d %d %d", &s->revenue, &s->cogs, &s->gift_cost);

    /* 批次：照檔案順序接在各商品後面，就會保持 FIFO 順序 */
    fgets(line, sizeof(line), fp);
    sscanf(line, "BATCHES %d", &count);
    for (int i = 0; i < count; i++) {
        int batch_id, qty, unit_cost;
        fgets(line, sizeof(line), fp);
        sscanf(line, "%15s %d %d %d", id, &batch_id, &qty, &unit_cost);

        product *p = find_product(s, id);
        if (p != NULL) {
            add_batch(p, batch_id, qty, unit_cost);
        }
    }

    fclose(fp);
    printf("OK LOAD\n");
}
