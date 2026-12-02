#ifndef STORE_H
#define STORE_H

typedef struct Batch
{
    int id;
    int qty;
    int unit_cost;

    struct Batch* next;
}Batch;
/**
struct Batch：結構本身的名稱，讓裡面的 next 可以指向同一種結構。
結尾的 Batch：`typedef` 建立的型別別名，讓之後可以簡寫成 Batch。
 */

typedef struct Product
{
    char id [16];
    char name [32];
    int price;
    Batch* head;
    Batch* tail;

    struct Product* next;
}Product;


typedef struct Store
{
    Product* products; // 指向 first product
    int next_batch_id; 
}Store;
//Store 是進入data的起點：先從 products 找到商品，再從商品的 head 找到它的批次。

/* Returns 0 after QUIT; returns 1 to keep reading commands. */
int store_execute_command(const char *line);

#endif