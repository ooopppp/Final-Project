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

typedef struct CartItem
{
    Product *product;
    int qty;
}CartItem;

typedef struct Cart
{
    char id [16];
    CartItem items [100];
    int item_count;
    int active; 
}Cart;

typedef struct Promo
{
    int active;
    Product *a;
    int n;
    Product *b;
    int percent;
}Promo;

typedef struct Store
{
    Product* products; // 指向 first product
    int next_batch_id; 
    int revenue;
    int cogs; //累計售出商品的進貨成本
    int gift_cost;
    Cart carts[10];
    Promo promo;
}Store;
//Store 是進入data的起點：先從 products 找到商品，再從商品的 head 找到它的批次。

/* Returns 0 after QUIT; returns 1 to keep reading commands. */
int store_execute_command(Store *store, const char *line);

//把已存在的 Store ，設定成剛開店、沒有商品
void store_init(Store *store);

//判斷商品是否已存在，QUERY 也要找到指定商品
Product *store_find_product(Store *store, const char *id);

Product *product_create(const char *id, const char *name);

//把 new product 依 ID 接進 store query
void store_insert_product(Store *store, Product *product);

//free memories
void store_free(Store *store);

//建立一個批次，並接到 batch 後
int product_add_batch(Store *store, Product *product, int qty, int unit_cost);

// input improt 
void store_import(Store *store, const char *filename);

// 查看 products and its batch
void store_query(Store *store, const char *id);

//set or renew product price
void store_price(Store *store, const char *id, int price);

//顯示every products stock & import value 
void store_report(Store *store);

//建立一台 empty cart
void store_cart(Store *store, const char *id);

//依 ID finds 使用中的 Cart
Cart *store_find_cart(Store *store, const char *id);

//把 product add into carts
void store_add(Store *store, const char *cid, const char *pid, int qty);

// FIFO 扣貨
int product_take_stock(Product *product, int qty);

//把 cart 按 product ID 排序
void cart_sort_items(Cart *cart);

//開始 CHECKOUT
void store_checkout(Store *store, const char *cid);

//算 promotion
void store_promo(Store *store, const char *aid, int n, const char *bid, int percent);

//送贈品
Product *store_find_gift(Store *store);

// Implement SAVE，把store status 寫進 file
void store_save(Store *store, const char *filename);

// Implement LOAD
void store_load(Store *store, const char *filename);
#endif