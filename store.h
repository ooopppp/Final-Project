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

//把已存在的 Store ，設定成剛開店、沒有商品
void store_init(Store *store);

//判斷商品是否已存在，QUERY 也要找到指定商品
Product *store_find_product(Store *store, const char *id);

Product *product_create(const char *id, const char *name);

//把 new product 依 ID 接進 store query
void store_insert_product(Store *store, Product *product);

//free memories
void store_free(Store *store);
#endif