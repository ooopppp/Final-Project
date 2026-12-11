# Final Project Report: Store Inventory and Multi-Batch Pricing System


## 0. Basic Information

| Item | Content |
| --- | --- |
| Name | 莊智鈞 |
| Student ID | 115550113 |
| GitHub repo URL | https://github.com/ooopppp/Final-Project.git |
| Development environment | Windows 11, Visual Studio Code, MSYS2 GCC 15.2.0; Linux verification on WSL Ubuntu. |
| Did you use AI? | Yes |

## 1. Program Structure


| File | Job | Main functions / contents |
| --- | --- | --- |
| `main.c` | 建立 Store data 並 read instructions，最後在結束前 free memory | main() |
| `store.c` | 解析 commands 並 implement inventory, shopping cart, checkout, promotion, free gift, and file save/load 等 func | store_execute_command()、store_import()、store_checkout()、store_save()、store_load()，and functions for searching, list operations, and memory management. |
| `store.h` | Defines data types shared across files and declares function interfaces. | Batch、Product、CartItem、Cart、Promo、Store, and declare funcs. |

After the program starts, main() creates a Store and calls store_init(&store) to set the item list head, batch number, cumulative amount, shopping cart, and promotion data to their initial states.It then uses fgets() to read a full line of input from standard input (until EOF or \n) and passes it to store_execute_command() in store.c.

For example, when PRICE P001 100 comes in, store_execute_command() irst reads the command name with sscanf() and compares it using strcmp(). In this case it calls store_price() to update the item's price. Noted that what we passed in is the address of the store,so the function can modify the same store data. main.c obtains the function declarations through store.h, and the Makefile compiles and links the two .c files into a single program.

After handling a regular command, it returns 1, allowing main() to continue reading input. Even if a command outputs an error message, it continues waiting for the next line. When QUIT is received, the command function outputs BYE followed by a newline and returns 0; main() exits the loop, calls store_free(), and finally returns 0.


**Note**

checker.c is a provided standalone testing tool provided by TA that has its own main() and isn't included in the inventory program's SRCS.


## 2. Data Structures


```c
typedef struct Batch
{
    int id;
    int qty;
    int unit_cost;
    struct Batch *next;
} Batch;

typedef struct Product
{
    char id[16];
    char name[32];
    int price;
    Batch *head;
    Batch *tail;
    struct Product *next;
} Product;

typedef struct CartItem
{
    Product *product;
    int qty;
} CartItem;

typedef struct Cart
{
    char id[16];
    CartItem items[100];
    int item_count;
    int active;
} Cart;

typedef struct Promo
{
    int active;
    Product *a;
    int n;
    Product *b;
    int percent;
} Promo;

typedef struct Store
{
    Product *products;
    int next_batch_id;
    int revenue;
    int cogs;
    int gift_cost;
    Cart carts[10];
    Promo promo;
} Store;
```


| Struct | Key Fields and Purpose |
| --- | --- |
| `Batch` | `id` is the store-wide batch ID; `qty` is the remaining quantity in this batch; `unit_cost` is the purchase unit cost; `next` points to the next batch of the same product. |
| `Product` | `price == -1` means that the price hasn't been set yet. `head` points to the oldest remaining batch, and `tail` points to the newest batch. `next` links to the next product, and the product list is sorted by ID. |
| `CartItem` | `product` points to an existing product node without copying the entire product; `qty` records the purchase quantity. Adding to the cart doesn't deduct or reserve inventory beforehand. |
| `Cart` | `items` stores up to 100 products; `item_count` indicates how many slots are in use; `active` indicates whether the cart is still open. |
| `Promo` | `a` and `b` point to the promotional products; when the purchased quantity of A reaches `n`, B is priced at `percent`%. |
| `Store` | `products` is the head of the product list; `next_batch_id` is the ID used for the next restock. `revenue`, `cogs`, and `gift_cost` respectively means accumulate revenue, cost of goods sold, and free gift cost. |

Noted that id[16] and name[32] hold up to 15 and 31 characters respectively, reserving one slot for the null terminator '\0'.Product inventory is calculated by summing the qty of all batches, without storing a separate total inventory count.

Diagram: (to be added)

![Relationships between Store, Product, Batch, and CartItem](./data-structures.jpg)

- How do you keep the batches of a product in FIFO order?

 Ans: product_add_batch() in store.c always appends new batches after tail, and product_take_stock() always deducts stock from head. Therfore, batches added earlier are used first. If the first batch is added to an empty list, both head and tail point to the new batch.

- When is a batch freed, and how do you free all memory at QUIT?

 Ans: When product_take_stock() uses up a batch and brings its quantity to 0, it first points head to the next batch and then calls free() on the old batch. If no batches left, it also sets tail to NULL. Noted that the product node is retained so that sold-out products can still be queried or restocked.

 After QUIT, main() calls store_free(). store_free() goes through the products one by one, freeing all batches of each product first before freeing the product itself. Noted that before each 
 free(), it saves the address of the next node to avoid reading next from already freed memory.

 The shopping cart and its items are fixed-size arrays within Store, so they don't need to be freed one by one; the product pointers inside them aren't freed separately either, avoiding double-freeing the same product.

## 3. Key Logic


### 3.1 IMPORT


store_import() in store.c first opens the file and then reads it line by line using fgets(). 
The processing steps for each line are as follows:

1. Use strstr() to locate ###, @@@, and &&&.

2. Replace the first character of each 分隔符號 with '\0' to split the different fields in place within the same character array.

3. id points to the start of the line, and name points right after ###; the quantity and purchase unit cost are converted to integers using atoi().

4. Using store_find_product() to search for the product . If it doesn't exist, call product_create() to create it, then use store_insert_product() to insert it into the product list by ID.

5. Call product_add_batch() to add this restock line as a separate batch.

The name is taken directly from between ### and @@@ without splitting on or trimming whitespace, so internal, leading, and trailing spaces in the name are preserved.

If the product already exists, its original node, name, and price are retained, and only a new batch is added. The new batch uses store->next_batch_id and increments it by 1 after creation, so different products share the same batch ID sequence.

### 3.2 CHECKOUT


store_checkout() in store.c follows a "validate everything first, then calculate pricing and deduct stock" steps:

1. Use store_find_cart() to find an active shopping cart; if there's none, output ERR NO_CART.

2. Once found, immediately set active to 0, so we can ensure that the cart is closed regardless of whether checkout succeeds or fails.

3. Use cart_sort_items() to sort the items by product ID.

4. Check each item in sorted order: first verify that the product has a price set, then sum its batch quantities to confirm sufficient stock.

5. Only after all items pass validation does it calculate the totals, call product_take_stock() to deduct stock, and process free gifts and cumulative amounts.

There's no any modifications to any batches or cumulative amounts, therefore, a failed check on any item will not leave stock partially deducted during validation step. On failure, inventory and cumulative amounts remain unchanged, while the cart is still closed.

Pricing uses the selling prices and promotions in effect at checkout. Product B, when qualified for a promo., uses the promo. percentage, while all other products use 100. The subtotal for each item is:              
         subtotal = (price * qty * percent + 50) / 100;

(Subtotal 在計算 the entire item後四捨五入.)

FIFO stock deduction is processed by product_take_stock(). In each step, it takes the smaller of the "remaining needed qty." and the "remaining qty. in the batch" from head, accumulates the cost, and reduces the qty. . Once a batch is used up, it is removed and freed, and the process continues with the next batch until the demand is met.

Free gifts are processed after stock deduction is complete for all purchased items, with the number of gifts given equal to total / 1000.
For each gift given, store_find_gift() is called again:

* Only consider products that are priced and still have stock remaining.

* Compare "selling price − oldest batch's purchase unit cost" and select the smallest* difference
one.

* If the difference is tied, select the one with the smaller ID.

* Deduct one unit using product_take_stock(gift, 1), then re-select the next gift.

We must re-select each time due to giving away a unit may use up the oldest batch, changing the cost and candidate order. Free gift cost is accumulated separately in gift_cost and isn't added to the cost of goods sold (cogs).

### 3.3 SAVE and LOAD


store_save() in store.c sequentially writes out the next batch ID, product data, promotions, cumulative amounts, and remaining batches. Products are placed by ID, and each product's batches are written starting from head in FIFO order.

Sold-out products are still saved, however used up batches have already been freed and aren't written. Shopping carts and memory addresses aren't written to the file; products in promotions are represented by their IDs.

The reconstruction steps for store_load() are as follows:

1. Open the file first; only upon success, call store_free() and store_init() to clear the old state and close any existing shopping carts.

2. Temporarily store NEXT_BATCH from the file.

3. Rebuild the products using product_create() and store_insert_product(), then restore their selling prices.

4. Look up the new nodes by product ID to re-establish the a and b pointers in promotions, and restore the cumulative amounts.

5. Call product_add_batch() in file order to append each batch to the tail of its product, then restore the new batch's id to the original ID recorded in the file.

6. Finally, restore next_batch_id to the temporarily stored value.

Due to batches are appended to tail in the order they were saved, the FIFO order remains the same. The next batch ID is read back directly in stead of inferring from the remaining batches, since newer batches may have already been used up.

Product names are read as a full line using fgets(), followed by:
               line[strcspn(line, "\r\n")] = '\0';

Noted that it only removes newline characters without removing whitespace, so names containing spaces—or even consisting entirely of spaces—are preserved.

### 3.4 Error Handling



All of the mentioning errors are checked in store.c; upon outputting the error, the function returns instantly to prevent subsequent operations from executing.

| Error | Detection Location | Condition |
| --- | --- | --- |
| `ERR FILE_OPEN` | `store_import()`、`store_save()`、`store_load()` | `fopen()` returns `NULL`。 |
| `ERR NO_PRODUCT` | `store_query()`、`store_price()`、`store_add()` | `store_find_product()` returns `NULL`。 |
| `ERR NO_CART` | `store_add()`、`store_checkout()` | `store_find_cart()` cannot find an active shopping cart. |
| `ERR NO_PRICE` | `store_checkout()` | The product currently being checked has `price == -1`。 |
| `ERR INSUFFICIENT pid` | `store_checkout()` | The sum of remaining qty. across all batches of the product is less than the purchase qty. . |

store_add() finds the shopping cart first and only looks for the product after succeeding. Therefore, if ADD faces both an inactive cart and a nonexistent product at the same time, it outputs ERR NO_CART first and returns immediately.

CHECKOUT sorts the products first, then checks "price, then stock" for each product in order. Therfore, an insufficient stock error on a product with a smaller ID may be reported before a missing price error on a later product.

store_load() doesn't call store_free() or store_init() until fopen() has succeeded. Therefore, if opening the file fails, all products, batches, promotions, cumulative amounts, and shopping carts remain the same. Parsing after a successful file open assumes the valid file format (This assumption is guaranteed by the assignment); no recovery functions for corrupted files is currently implemented.

In addition, the result of malloc() is checked whenever creating a product or batch. If allocation fails, IMPORT or LOAD closes the file, frees the store's currently allocated dynamic memory, and terminates the program with exit(EXIT_FAILURE).


## 4. Testing



I used the official checker.c to compare the program's standard output and the files generated by SAVE. In addition to the public test cases P01–P10, I added custom test cases (generated by codex) H01–H07 to verify error ordering, post-failure states, FIFO, promotions, free gifts, and save/load edge cases.

Up to date, all 10 public test cases and 7 custom test cases have passed. Verification was completed on both Windows and Linux; on Linux, the program was compiled with the official Makefile and checked for memory operations using Valgrind.

The testing environment includes MSYS2 GCC on Windows, as well as GCC 15.2.0, GNU Make 4.4.1, and Valgrind 3.26.0 on WSL Ubuntu.

```text
gcc -std=c11 -Wall -Wextra main.c store.c -o inventory -lm
Program: C:\Users\jdjdj\Desktop\final-project\inventory.exe
Tests:   C:\Users\jdjdj\Desktop\final-project\tests

PASS P01
PASS P02
PASS P03
PASS P04
PASS P05
PASS P06
PASS P07
PASS P08
PASS P09
PASS P10

Result: 10 of 10 tests passed.
```


| # | What it checks | Result |
| --- | --- | --- |
| P01–P10 | Official public test cases covering command output, inventory, checkout, promotions, free gifts, save/load, and error handling. | Pass |
| H01 | CHECKOUT error ordering by product ID; unchanged inventory and cumulative amounts after checkout failure, with the cart closed. | Pass |
| H02 | Cross-batch FIFO, removal of used up batches, and batch IDs and selling prices after restocking sold-out products. | Pass |
| H03 | Negative price-cost differences for free gifts, tie-breaking by ID, re-selection after each gift given, and insufficient gift stock. | Pass |
| H04 | Preserving state on LOAD file-open failure, closing carts on successful load, and restoring batch IDs, whitespace in names, promotions, and cumulative amounts. | Pass |
| H05 | Whole-item discount rounding, promotion thresholds and replacements, and using prices and promotions in effect at checkout. | Pass |
| H06 | Free gift thresholds at discounted totals of 999, 1000, and 2000, as well as output when no eligible gift items are available. | Pass |
| H07 | 100 products, 10 carts, 100 products in a single cart, quantity limits, maximum-length strings, whitespace in names, large costs, and SAVE/LOAD. | Pass |

Saved file contents were also compared for H04 and H07. before.txt, sold_out.txt, and after.txt in H07 all matched expectations, confirming that sold-out products are still saved and that the original data can be restored after loading.

Memory checks were implemented in batches: P01–P10 and H01–H04 were checked first, followed by the newly added H05–H07. The Valgrind logs for all cases showed:
               All heap blocks were freed -- no leaks are possible
               ERROR SUMMARY: 0 errors from 0 contexts (suppressed: 0 from 0)

Known issues: "None known"

## 5. Problems and Fixes


The following problems is organized by major implementation and testing section, summarizing the problems I encountered and how they were fixed during data initialization, list operations, command processing, and test case verification.

### Problem 1: Creating local variables during initialization instead of modifying store

- **Problem:** The initial store_init() wrote Product *products = NULL; and int next_batch_id = 1;, leaving the fields inside the store unset.
- **Cause:** Those two lines declared new local variables inside the function, which occupy different memory from the members of the passed-in Store. Even with identical names, they don't automatically modify the struct.
- **Fix:** Changed them to store->products = NULL; and store->next_batch_id = 1; in store_init() in store.c to modify the caller's store data through the pointer.


### Problem 2: Using a string copy function on tnteger and pointer fields  

- **Problem:** The initial product_create() used strcpy(product->price, -1) and attempted to use strcpy() to set head, tail, and next to NULL.
- **Cause:** I confused string copying with regular assignment. strcpy() only copies string contents into a writable char array and can't be used to assign integers or list pointers.
- **Fix:** In product_create() in store.c, only used strcpy() for id and name; changed the price assignment to product->price = -1;, and directly assigned NULL to each pointer.


### Problem 3: Linked list traversal and pointer linking errors

- **Problem:** The initial store_insert_product() used current++ to move the pointer foward, used || in the search condition, and had incomplete pointer updates at the insertion point.
- **Cause:** I incorrectly treated the linked list like a contiguous array . Traversal must follow next pointers because separately allocated nodes are not guaranteed to be contiguous. current++ doesn't move to the next node; using || could also attempt to access current->id when current == NULL.
- **Fix:** I changed it to current = current->next and used current != NULL && ... as the condition. After finding the insertion position, set product->next = current first, then updated store->products or previous->next to link the new node into the list.


### Problem 4: Advancing to the wrong position after freeing a batch

- **Problem:** After saving the address of the next batch and freeing the current batch, the initial store_free() continued traversal using batch = next_batch->next.
- **Cause:** next_batch is already the next node, so accessing next again skips a batch; if it is NULL, it also dereferences a null pointer.
- **Fix:** I changed it to batch = next_batch. The entire loop now follows the pattern: save the next address, free the current node, and move to the saved address. The deallocation process is verified afterward using Valgrind.


### Problem 5: First batch not linked to head

- **Problem:** When product->tail == NULL, the initial product_add_batch() only wrote product->head; without linking the new batch to the head of the list.
- **Cause:** Writing a member name by itself doesn't modify its value. Even though tail was later pointed to the new batch, head remained NULL, so inventory queries and deallocation starting from head could not find that batch.
- **Fix:** I changed the empty-list branch in product_add_batch() in store.c to product->head = batch;. Then uniformly set product->tail = batch; so the first batch becomes both the head and the tail of the list.


### Problem 6: Storing the result of atoi() in an integer pointer

- **Problem:** When parsing IMPORT, the initial code that I wrote int *qty = atoi(qty_sep + 3);, and used the same pattern for unit_cost
- **Cause:** atoi() returns a converted integer value, however int * is a pointer type that stores the address of an integer. Quantity and cost require numeric values, not memory addresses.
- **Fix:** Just changed them into int in store_import() in store.c.


### Problem 7: Placing IMPORT failure handling in the normal execution path

- **Problem:** When initially making up the IMPORT flow, fclose(fp), store_free(store), and exit(EXIT_FAILURE) were placed directly inside the read loop without being placeed in a failure condition.
- **Cause:** The cleanup and termination code executed unconditionally; even when product creation succeeded, the program exited after processing the first entry and failed to read the remaining data.
- **Fix:** Moved these operations into the product or batch allocation failure branches in store_import() in store.c. The normal execution path continues reading the next line, closing the file and outputting OK IMPORT only after the loop finishes.


### Problem 8: Comparing the function name instead of its return value

- **Problem:** After calling product_add_batch() in IMPORT, if (product_add_batch == 0) was used to check whether it succeeded.
- **Cause:** product_add_batch is the function name, not the result returned by the call
- **Fix:** I stored the return value with int success = product_add_batch(...) in store_import(), then checked success == 0. Only increased the imported batch count on success.


### Problem 9: Using the assignment operator instead of equality in a NULL check

- **Problem:** The initial store_query() used if (product = NULL) to check whether a product existed.
- **Cause:** = is assignment, whereas == is comparison.
- **Fix:** Just changed = to == in store_query() in store.c.


### Problem 10: REPORT prints uninitialized cumulative amounts

- **Problem:** Inventory information in P02 was correct, but REVENUE, COGS, and GIFTCOST printed unreasonable values instead of the expected 0
- **Cause:** After adding the cumulative amount fields, they weren't initialized in store_init(). Store store is a local var. , which doesn't automatically initialize all its fields to zero.
- **Fix:** I dirctly set revenue, cogs, and gift_cost to 0 in store_init() in store.c. After fixing this issue, I re-ran P02 and confirmed the output was correct.


### Problem 11: LOAD command didn't parse the filename first

- **Problem:** Running LOAD seed.txt in H04 output ERR FILE_OPEN, which caused subsequent ADD and SAVE results to deviate from expectations.
- **Cause:** The LOAD branch in store_execute_command() passed filename to store_load() without first parsing the filename from the command.
- **Fix:** I added filename parsing before calling store_load(). Re-ran H04 and confirmed that data loading, cart state, and saved file contents all matched expectations.


## 6. AI Usage


| Item | Content |
| --- | --- |
| AI tools used | ChatGPT, Gemini |
| Overall amount | Used multiple times during development for understanding specifications, learning structs and pointers, breaking down features, and debugging; also used for test case design, partial test execution, and organizing report drafts. Noted that I didn't directly use AI to generate code. |

| # | What you used it for | What you adopted, changed or rejected | How you verified it |
| --- | --- | --- | --- |
| 1 | Debugging | Sometimes compiling error, functions didn't work as expected, I'll let chat gpt to give me hint to fix it | I'll complie code again, and verify the logic of the code |
| 2 | Reviewing basics | I wrote the core functionality and reviewed field purposes, pointer updates, and memory lifecycles with AI. | I traced the programflow, ran smoke tests and public test cases. Ensure what I code are wright. |
| 3 | Setting up the initial skeleton and planning the implementation order | Adopted the division of main.c, store.c, and store.h. Implementing inventory, shopping cart, checkout, promotions, free gifts, and save/load sequentially. | Compiled with Makefile, verified QUIT output and program exit status, then ran tests phase by phase. |
| 4 | Designing custom test cases H01–H07 | Adopted cases covering error priority, post-failure states, FIFO, free gifts, and LOAD edge cases | Used the official checker to compare outputs and specified saved files, and ran Valgrind on Linux. |
| 5 | Organizing report drafts | Used AI to organize the architecture of the paragraph based on the current source code and conversation logs. | Cross-checked against actual functions, test outputs, and development logs to confirm descriptions matched the implementation, then revised them based on my own understanding. |
| 6 | Translating my report | I use AI to translate my report into English from Chinese | I'd read it again and rewrited some paragraph by myself |
