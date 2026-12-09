#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "store.h"

int store_execute_command(Store *store, const char *line)
{
    char command[16];

    if (sscanf(line, "%15s", command) != 1)
    {
        return 1;
    }

    if (strcmp(command, "QUIT") == 0)
    {
        puts("BYE");
        return 0;
    }
    else if (strcmp(command, "IMPORT") == 0)
    {
        char filename[131];

        sscanf(line, "%15s %130s", command, filename);
        store_import(store, filename);
    }
    else if (strcmp(command, "QUERY") == 0)
    {
        char id[16];

        sscanf(line, "%15s %15s", command, id);
        store_query(store, id);
    }
    else if (strcmp(command, "PRICE") == 0)
    {
        char id[16];
        int price;

        sscanf(line, "%15s %15s %d", command, id, &price);
        store_price(store, id, price);
    }
    else if (strcmp(command, "REPORT") == 0)
    {
        store_report(store);
    }
    else if (strcmp(command, "CART") == 0)
    {
        char id[16];

        sscanf(line, "%15s %15s", command, id);
        store_cart(store, id);
    }
    else if (strcmp(command, "ADD") == 0)
    {
        char cid[16];
        char pid[16];
        int qty;

        sscanf(line, "%15s %15s %15s %d", command, cid, pid, &qty);
        store_add(store, cid, pid, qty);
    }
    else if (strcmp(command, "CHECKOUT") == 0)
    {
        char cid[16];

        sscanf(line, "%15s %15s", command, cid);
        store_checkout(store, cid);    
    }
    else if (strcmp(command, "PROMO") == 0)
    {
        char aid[16];
        char bid[16];
        int n;
        int percent;

        sscanf(line, "%15s %15s %d %15s %d",command, aid, &n, bid, &percent);        
        store_promo(store, aid, n, bid, percent);    
    }
    else if (strcmp(command, "SAVE") == 0)
    {
        char filename[131];
        
        sscanf(line, "%15s %130s", command, filename);        
        store_save(store, filename);    
    }
    else if (strcmp(command, "LOAD") == 0)
    {
        char filename[131];
        
        sscanf(line, "%15s %130s", command, filename);
        store_load(store, filename);       
    }

    
    /* shortcut: Only QUIT is implemented; add commands in later milestones. */
    return 1;
}

void store_init(Store *store)
{
    store -> products = NULL;    
    store -> next_batch_id = 1;
    store->revenue = 0;
    store->cogs = 0;
    store->gift_cost = 0;

    for (int i = 0; i < 10; i ++)
    {
        store->carts[i].active = 0;
        store->carts[i].item_count = 0;
        store->carts[i].id[0] = '\0';
    }

    store->promo.active = 0;
    store->promo.a = NULL;
    store->promo.b = NULL;
    store->promo.n = 0;
    store->promo.percent = 100;
}

Product *store_find_product(Store *store, const char *id)
{
    //copy第一個商品的address
    Product *current = store->products;

    while (current != NULL)
    {
        if (strcmp(current->id, id) == 0)
        {
            return current;
        }
        else
        {
            current = current -> next; 
        }
    }
    
    return NULL;

}

Product *product_create(const char *id, const char *name)
{
    Product* product = (Product *)malloc(sizeof *product);

    if (product == NULL)
    {
        return NULL;
    }

    strcpy(product->id, id);
    strcpy(product->name, name);
    product->price = -1; 
    product->head = NULL;
    product->tail = NULL;
    product->next = NULL;

    return product;
}

void store_insert_product(Store *store, Product *product)
{
    Product *previous = NULL;
    Product *current = store->products;

    /**previous → 插入位置之前的商品 ， current  → 插入位置之後的商品 */
    while (current != NULL && strcmp(current->id, product->id) < 0)
    {
        previous = current;
        current = current -> next;
    }

    product->next = current;
    
    if (previous == NULL)
    {
        // new product放前面，更新 store->products，讓它指向新商品
        store->products = product;
    }
    else
    {
        //前一個商品指向新商品
        previous->next = product;
    }

    /**搜尋時移動 local pointer，找到位置後才改*/
}

void store_free(Store *store)
{
    Product *current = store->products;

    while (current != NULL)
    {
        //先保存下一個商品的位址
        Product *next_product = current -> next;

        //先free current batch底下的所有批次
        Batch *batch = current->head;
        while (batch != NULL)
        {
            Batch *next_batch = batch->next;
            free(batch);
            batch = next_batch;
        }

        //先清批次，再free products 
        free (current);
        current = next_product;
    }
    
    /* 清除已失效的商品串列入口 */
    store->products = NULL;
}
/**先存 next node address，再free current node，最後移到 next node */

int product_add_batch(Store *store, Product *product, int qty, int unit_cost)
{
    Batch *batch = malloc(sizeof *batch);

    if (batch == NULL)
    {
        return 0;
    }

    batch->id = store->next_batch_id;
    batch->qty = qty;
    batch->unit_cost = unit_cost;
    batch->next = NULL;

    if (product -> tail == NULL)
    {
        product->head = batch;    
    }
    else 
    {
        product->tail->next = batch;
    }

    //最後都要讓 product->tail 指向 new batch
    product->tail = batch;

    store->next_batch_id ++;

    return 1;
}

void store_import(Store *store, const char *filename)
{
    FILE *fp = fopen(filename, "r");

    if (fp == NULL)
    {
        printf ("ERR FILE_OPEN\n");

        return;
    }

    char line[131];
    int batch_count = 0;
    
    while (fgets(line, sizeof line, fp) != NULL)
    {
        //解析 Import 並加入庫存(找到sep sign)
        char *name_sep = strstr(line, "###");
        char *qty_sep = strstr(line, "@@@");
        char *cost_sep = strstr(line, "&&&");

        //sep 位置改成 string end
        *name_sep = '\0';
        *qty_sep = '\0';
        *cost_sep = '\0';

        // sep sign 都有 3 char
        char *id = line;
        char *name = name_sep + 3;
        int qty = atoi(qty_sep + 3);
        int unit_cost = atoi(cost_sep + 3);
        // atoi 把 string 轉成 int 

        Product *product = store_find_product(store, id);

        if (product == NULL)
        {
            product = product_create(id, name);
            if (product == NULL)
            {
                fclose(fp); // 關閉 import。
                store_free(store); //釋放商店資料。
                exit(EXIT_FAILURE); // end code (FAIL Status)。
            }
            store_insert_product(store, product);
        }

        int success = product_add_batch(store, product, qty, unit_cost);

        if (success == 0)
        {
            fclose(fp);
            store_free(store);
            exit(EXIT_FAILURE);
        }
        else 
        {
            batch_count ++;
        }
    }

    fclose(fp);

    printf("OK IMPORT %d\n", batch_count);
}

void store_query(Store *store, const char *id)
{
    Product *product = store_find_product(store, id);

    if (product == NULL)
    {
        printf ("ERR NO_PRODUCT\n");

        return;
    }

    int stock = 0;
    Batch *batch = product->head;

    while (batch != NULL)
    {
        stock += batch->qty;
        batch = batch->next;
    }

    /* 輸出 product info */
    if (product->price == -1)
    {
        //尚未定價
        printf("QUERY %s %s price=none stock=%d\n", product->id, product->name, stock);
    }
    else
    {
        //已定價    
        printf("QUERY %s %s price=%d stock=%d\n", product->id, product->name,
            product->price, stock);
    }

    /* 重新從 first batch 開始，輸出 batch info */
    batch = product->head;

    while (batch != NULL)
    {
        printf("  #%d qty=%d cost=%d\n", batch->id, batch->qty, batch->unit_cost);

        batch = batch->next;
    }
}

void store_price(Store *store, const char *id, int price)
{
    Product *product = store_find_product(store, id);

    if (product == NULL)
    {
        printf("ERR NO_PRODUCT\n");

        return;
    }

    product->price = price;
    printf("OK PRICE %s %d\n", product->id, product->price);
}

void store_report(Store *store)
{
    printf("REPORT\n");

    Product *product = store->products;

    while (product != NULL)
    {
        int stock = 0;
        int value = 0;

        //start from the first
        Batch *batch = product->head;

        while (batch != NULL)
        {
            stock += batch->qty;
            value += batch->qty * batch->unit_cost;
            batch = batch->next;
        }

        if (stock > 0)
        {
            printf("  %s stock=%d value=%d\n", product->id, stock, value);
        }

        product = product->next;
    }

    printf("REVENUE %d\n", store->revenue);
    printf("COGS %d\n", store->cogs);
    printf("GIFTCOST %d\n", store->gift_cost);
    printf("PROFIT %d\n", store->revenue - store->cogs - store->gift_cost);
}

void store_cart(Store *store, const char *id)
{
    for (int i = 0; i < 10; i ++)
    {
        Cart *cart = &store->carts[i];

        if (cart->active == 0)
        {
            strcpy(cart->id, id);
            cart->item_count = 0;
            cart->active = 1;

            printf("OK CART %s\n", cart->id);
            return;
        }
    }
}

Cart *store_find_cart(Store *store, const char *id)
{
    for (int i = 0; i < 10; i ++)
    {
        Cart *cart = &store->carts[i];

        if (cart->active == 1 && strcmp(cart->id, id) == 0)
        {
            return cart;
        }
    }

    return NULL;
}

void store_add(Store *store, const char *cid, const char *pid, int qty)
{
    Cart *cart = store_find_cart(store, cid);
    if (cart == NULL)
    {
        printf("ERR NO_CART\n");
        return;
    }

    //找商品
    Product *product = store_find_product(store, pid);
    if (product == NULL)
    {
        printf("ERR NO_PRODUCT\n");
        return;
    }

    // 有這個商品：累加
    for (int i = 0; i < cart->item_count; i++)
    {
        CartItem *item = &cart->items[i];

        if (item->product == product)
        {
            item->qty += qty;
            printf("OK ADD %s %s %d\n", cid, pid, item->qty);
            return;
        }
    }

    // 尚未加入這個商品：使用下一個空位
    CartItem *item = &cart->items[cart->item_count];
    item->product = product;
    item->qty = qty;
    cart->item_count++;

    printf("OK ADD %s %s %d\n", cid, pid, item->qty);
}

int product_take_stock(Product *product, int qty)
{
    int cost = 0;

    while (qty > 0)
    {
        Batch *batch = product->head;
        int take = qty;

        if (take > batch->qty)
        {
            take = batch->qty;
        }

        cost += take * batch->unit_cost;
        batch->qty -= take;
        qty -= take;

        //這一批耗盡，立即移除並 free
        if (batch->qty == 0)
        {
            product->head = batch->next;

            if (product->head == NULL)
            {
                product->tail = NULL;
            }

            free(batch);
        }
    }

    return cost;
}

void cart_sort_items(Cart *cart)
{
    for (int i = 0; i < cart->item_count - 1; i++)
    {
        for (int j = i + 1; j < cart->item_count; j++)
        {
            if (strcmp(cart->items[i].product->id,cart->items[j].product->id) > 0)
            {
                //交換要交換整個 CartItem，不能只換 item's pointer。
                CartItem temp = cart->items[i];
                cart->items[i] = cart->items[j];
                cart->items[j] = temp;
            }
        }
    }
}   

void store_checkout(Store *store, const char *cid)
{
    Cart *cart = store_find_cart(store, cid);

    if (cart == NULL)
    {
        printf("ERR NO_CART\n");
        return;
    }

    // 成功或失敗都 inactive ，但保留 item 來結帳。
    cart->active = 0;

    cart_sort_items(cart);

    for (int i = 0; i < cart->item_count; i++)
    {
        CartItem *item = &cart->items[i];
        Product *product = item->product;

        // 先檢查價格再庫存。
        if (product->price == -1)
        {
            printf("ERR NO_PRICE\n");
            return;
        }

        int stock = 0;
        Batch *batch = product->head;

        while (batch != NULL)
        {
            stock += batch->qty;
            batch = batch->next;
        }

        if (stock < item->qty)
        {
            printf("ERR INSUFFICIENT %s\n", product->id);
            return;
        }
    }

    // 計算有無 promo
    int promo_applies = 0;

    if (store->promo.active == 1)
    {
        for (int i = 0; i < cart->item_count; i++)
        {
            CartItem *item = &cart->items[i];

            if (item->product == store->promo.a &&item->qty >= store->promo.n)
            {
                promo_applies = 1;
                break;
            }
        }
    }


    /* 所有商品檢查通過，下一步計價並扣貨。 */

    int total = 0, cost = 0;
    printf("RECEIPT %s\n", cid);

    for (int i = 0; i < cart->item_count; i++)
    {
        CartItem *item = &cart->items[i];
        Product *product = item->product;

        int percent = 100;

        if (promo_applies == 1 && product == store->promo.b)
        {
            percent = store->promo.percent;
        }

        int subtotal = (product->price * item->qty * percent + 50) / 100;

        total += subtotal;
        cost += product_take_stock(product, item->qty);

        if (percent == 100)
        {
            printf("  %s x%d @%d = %d\n", product->id, item->qty,
                 product->price, subtotal);
            }
        else
        {
            printf("  %s x%d @%d *%d%% = %d\n", product->id, item->qty
                , product->price, percent, subtotal);
        }
    }

    printf("TOTAL %d\n", total);
    printf("COST %d\n", cost);

    int gift_target = total / 1000;
    int gift_given = 0; //應送
    int gift_cost = 0; //已送   

    while (gift_given < gift_target)
    {
        Product *gift = store_find_gift(store);

        if (gift == NULL)
        {
            break;
        }

        int unit_cost = product_take_stock(gift, 1);

        gift_cost += unit_cost;
        gift_given++;

        printf("GIFT %s @%d\n", gift->id, unit_cost); //進貨成本
    }

    if (gift_given == 0)
    {
        printf("GIFT none\n");
    }

    if (gift_given < gift_target) 
    {
        printf("GIFT_SHORT %d\n", gift_target - gift_given);
    }

    printf("PROFIT %d\n", total - cost - gift_cost);

    //gift costs 獨立記錄，不加進 COGS
    store->revenue += total;
    store->cogs += cost;
    store->gift_cost += gift_cost;
}

void store_promo(Store *store, const char *aid, int n, 
    const char *bid, int percent)
{
    store->promo.a = store_find_product(store, aid);
    store->promo.b = store_find_product(store, bid);
    store->promo.n = n;
    store->promo.percent = percent;
    store->promo.active = 1;

    printf("OK PROMO\n");
}

Product *store_find_gift(Store *store)
{
    Product *best = NULL;
    int best_margin = 0;

    Product *product = store->products;

    while (product != NULL)
    {
        //已定價且有庫存
        if (product->price != -1 && product->head != NULL)
        {
            //差額越小越優先
            int margin = product->price - product->head->unit_cost;

            if (best == NULL || margin < best_margin ||
                (margin == best_margin && strcmp(product->id, best->id) < 0))
            {
                best = product;
                best_margin = margin;
            }
        }

        product = product->next;
    }

    return best;
}

void store_save(Store *store, const char *filename)
{
    FILE *fp = fopen(filename, "w");

    if (fp == NULL)
    {
        printf ("ERR FILE_OPEN\n");

        return;
    }

    int product_count = 0;
    int batch_count = 0;
    Product *product = store->products;

    //計算 prodcut 與剩餘 batch 的 node 
    while (product != NULL)
    {
        product_count++;

        Batch *batch = product->head;
        while (batch != NULL)
        {
            batch_count++;
            batch = batch->next;
        }

        product = product->next;
    }

    //1.下一個批次 ID 
    fprintf(fp, "NEXT_BATCH %d\n", store->next_batch_id);

    //2.all product(包含已售完)
    fprintf(fp, "PRODUCTS %d\n", product_count);

    product = store->products;
    while (product != NULL)
    {
        fprintf(fp, "%s %d\n", product->id, product->price);
        fprintf(fp, "%s\n", product->name);

        product = product->next;
    }

    //3.promo 
    fprintf(fp, "PROMO %d\n", store->promo.active);

    if (store->promo.active == 1)
    {
        fprintf(fp, "%s %d %s %d\n",
                store->promo.a->id,
                store->promo.n,
                store->promo.b->id,
                store->promo.percent);
    }

    //4.累計金額
    fprintf(fp, "TOTALS %d %d %d\n",
            store->revenue,
            store->cogs,
            store->gift_cost);

    //5.剩餘批次：先商品 ID ，再 FIFO  
    fprintf(fp, "BATCHES %d\n", batch_count);

    product = store->products;
    while (product != NULL)
    {
        Batch *batch = product->head;

        while (batch != NULL)
        {
            fprintf(fp, "%s %d %d %d\n",
                    product->id,
                    batch->id,
                    batch->qty,
                    batch->unit_cost);

            batch = batch->next;
        }

        product = product->next;
    }

    fclose(fp);
    printf("OK SAVE\n");
}

void store_load(Store *store, const char *filename)
{
    FILE *fp = fopen(filename, "r");

    if (fp == NULL)
    {
        printf("ERR FILE_OPEN\n");
        return;
    }

    store_free(store);
    store_init(store);

    char line[131];
    int saved_next_batch_id;
    int product_count;

    //讀取下一個批次編號 (先保留) 
    fgets(line, sizeof line, fp);
    sscanf(line, "NEXT_BATCH %d", &saved_next_batch_id);

    //讀取 product count
    fgets(line, sizeof line, fp);
    sscanf(line, "PRODUCTS %d", &product_count);

    for (int i = 0; i < product_count; i++)
    {
        char id[16];
        int price;

        //第一行：商品 ID 與 price
        fgets(line, sizeof line, fp);
        sscanf(line, "%15s %d", id, &price);

        //第二行：完整名稱 (移除\n)
        fgets(line, sizeof line, fp);
        line[strcspn(line, "\r\n")] = '\0';

        Product *product = product_create(id, line);

        if (product == NULL)
        {
            fclose(fp);
            store_free(store);
            exit(EXIT_FAILURE);
        }

        product->price = price;
        store_insert_product(store, product);
    }

    //暫時避免未使用警告；完整載入後再恢復此編號
    (void)saved_next_batch_id;

    //讀取 promo
    fgets(line, sizeof line, fp);
    sscanf(line, "PROMO %d", &store->promo.active);

    if (store->promo.active == 1)
    {
        char aid[16];
        char bid[16];
        int n;
        int percent;

        fgets(line, sizeof line, fp);
        sscanf(line, "%15s %d %15s %d", aid, &n, bid, &percent);

        store->promo.a = store_find_product(store, aid);
        store->promo.b = store_find_product(store, bid);
        store->promo.n = n;
        store->promo.percent = percent;
    }

    //讀取 cogs
    fgets(line, sizeof line, fp);
    sscanf(line, "TOTALS %d %d %d",
        &store->revenue, &store->cogs, &store->gift_cost);

    //讀取 batch count
    int batch_count;

    fgets(line, sizeof line, fp);
    sscanf(line, "BATCHES %d", &batch_count);

    // 重建每個 batch
    for (int i = 0; i < batch_count; i++)
    {
        char pid[16];
        int batch_id;
        int qty;
        int unit_cost;

        fgets(line, sizeof line, fp);
        sscanf(line, "%15s %d %d %d",
            pid, &batch_id, &qty, &unit_cost);

        Product *product = store_find_product(store, pid);
        int success = product_add_batch(store, product, qty, unit_cost);

        if (success == 0)
        {
            fclose(fp);
            store_free(store);
            exit(EXIT_FAILURE);
        }

        //保留存檔中的原 batch id
        product->tail->id = batch_id;
    }

    //恢復存檔記錄的 next batch id
    store->next_batch_id = saved_next_batch_id;

    fclose(fp);
    printf("OK LOAD\n");
}
