/* main.c：一行一行讀指令，交給對應的函式處理 */
#include <stdio.h>
#include <string.h>
#include "store.h"

int main() {
    store s;
    store_init(&s);

    char command[ID_SIZE];
    char filename[LINE_SIZE];
    char id[ID_SIZE];
    char id2[ID_SIZE];
    int num, num2;

    /* 每個指令的第一個字是指令名稱，後面的參數依指令不同另外讀 */
    while (scanf("%15s", command) == 1) {
        if (strcmp(command, "IMPORT") == 0) {
            scanf("%255s", filename);
            do_import(&s, filename);
        } else if (strcmp(command, "PRICE") == 0) {
            scanf("%15s %d", id, &num);
            do_price(&s, id, num);
        } else if (strcmp(command, "PROMO") == 0) {
            scanf("%15s %d %15s %d", id, &num, id2, &num2);
            do_promo(&s, id, num, id2, num2);
        } else if (strcmp(command, "CART") == 0) {
            scanf("%15s", id);
            do_cart(&s, id);
        } else if (strcmp(command, "ADD") == 0) {
            scanf("%15s %15s %d", id, id2, &num);
            do_add(&s, id, id2, num);
        } else if (strcmp(command, "SHOW") == 0) {
            scanf("%15s", id);
            do_show(&s, id);
        } else if (strcmp(command, "REMOVE") == 0) {
            scanf("%15s %15s", id, id2);
            do_remove(&s, id, id2);
        } else if (strcmp(command, "COUPON") == 0) {
            scanf("%15s %d %d", id, &num, &num2);
            do_coupon(&s, id, num, num2);
        } else if (strcmp(command, "CHECKOUT") == 0) {
            scanf("%15s", id);
            do_checkout(&s, id);
        } else if (strcmp(command, "QUERY") == 0) {
            scanf("%15s", id);
            do_query(&s, id);
        } else if (strcmp(command, "TOP") == 0) {
            scanf("%d", &num);
            do_top(&s, num);
        } else if (strcmp(command, "REPORT") == 0) {
            do_report(&s);
        } else if (strcmp(command, "SAVE") == 0) {
            scanf("%255s", filename);
            do_save(&s, filename);
        } else if (strcmp(command, "LOAD") == 0) {
            scanf("%255s", filename);
            do_load(&s, filename);
        } else if (strcmp(command, "QUIT") == 0) {
            break;
        }
    }

    /* QUIT（或輸入結束）：free 所有記憶體 */
    free_all_carts(&s);
    free_all_products(&s);
    printf("BYE\n");
    return 0;
}
