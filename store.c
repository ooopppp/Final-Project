#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "store.h"

int store_execute_command(const char *line)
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

    /* shortcut: Only QUIT is implemented; add commands in later milestones. */
    return 1;
}

void store_init(Store *store)
{
    store -> products = NULL;    
    store -> next_batch_id = 1;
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

