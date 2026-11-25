# Project 4: Sales Transaction Processing and Analysis System in C

A menu-driven C program that records the sales of a small shop. It adds, displays, updates and deletes transactions, runs sales operations chosen through function pointers, filters with callback functions, searches, sorts, prints a sales report, and saves everything to a text file that loads again at the next start.

## Files

- [`sales_system.c`](sales_system.c): the header comment and `main`, which loads the transactions, runs the menu with a `switch`, then saves and frees the list.
- [`sales_system.h`](sales_system.h): the struct, the three function pointer types and every other function.
- [`transactions.txt`](transactions.txt): 12 sample transactions from a stationery shop. Notebook, Ballpoint Pen and Marker Set appear more than once.
- [`sample_run/output.txt`](sample_run/output.txt): two real runs on Ubuntu 24.04, typed from [`sample_run/input.txt`](sample_run/input.txt).

## How to run

```
gcc -Wall -Wextra -pedantic -std=c99 *.c -o sales_system
./sales_system
```

Run it from this folder so it finds `transactions.txt`.

## Program structure

```c
struct Transaction {
    int id;
    char product[50];
    int quantity;
    double unitPrice;
    double total;
    char date[11];
};
```

The total is always `quantity * unitPrice`. The program calculates it and never asks for it. `main` owns one dynamic array of transactions with two counters: `count` is how many are stored and `capacity` is how many fit before the array must grow. The `.h` file is grouped by job: input and validation, the list, the menu options, function pointers, callbacks, search, sort, report and files.

## Function pointers

```c
typedef void (*SalesOperation)(struct Transaction *list, int count);
```

Menu option 5 keeps the five operations in an array, `SalesOperation operations[5] = {totalRevenue, averageValue, highestTransaction, lowestTransaction, totalUnits};`. The user types a number from 1 to 5, and the program runs the chosen function with `operations[choice - 1](list, count)`. No `if` chain picks the operation: the choice is made at runtime through the pointer.

## Callback functions

```c
typedef int (*Condition)(struct Transaction *t, double number, char *text);
typedef int (*Compare)(struct Transaction *a, struct Transaction *b);
```

- `filterTransactions(list, count, condition, number, text)` walks the list and calls the `condition` it was given for each transaction. It prints the matches and returns how many there were. Menu option 6 passes one of three callbacks:
  - `isAboveAmount`: total above a typed amount.
  - `hasProduct`: product name contains a typed text, ignoring capitals.
  - `hasQuantityAtLeast`: counts the transactions with at least N units.
- `sortTransactions(list, count, compare)` is a bubble sort that calls the `compare` callback for every pair of neighbours. Menu option 8 passes `compareById`, `compareByProduct`, `compareByAmountAsc` or `compareByAmountDesc`.

## Dynamic memory allocation

- `makeRoom` gives the array its first block with `calloc` for 4 transactions. When the array is full it doubles the capacity with `realloc`.
- Every `calloc` and `realloc` result is checked. If memory runs out the program prints `ERROR: out of memory` and keeps the old list.
- Functions that can grow the list take `struct Transaction **list`, because `realloc` can move the array and the caller's pointer must be updated.
- Deleting a transaction moves the later ones down by one place. On exit `main` frees the array with `free`. Valgrind reports no leaks.

## Searching and sorting

- Searching is linear, in menu option 7. By ID it stops at the exact ID. By product it matches any name that contains the typed text, ignoring capitals. By amount it shows every transaction whose total is between a minimum and a maximum, both included.
- The amount filter and the amount search compare the total as it is printed with 2 decimals (`shownAmount`). For example, 3 x 8.95 is stored as 26.849999... and still matches a search for 26.85.
- Sorting is the bubble sort above. It sorts by ID, by product name A to Z, or by total amount, lowest first or highest first. `qsort` is not used.

## Sales report

Menu option 9 prints the number of transactions, the total revenue, the average transaction value, the highest and lowest values and the total quantity sold. It then asks for a product and prints the revenue for that product, or `0.00 (no sales found)`.

## File handling

- `saveTransactions` writes `transactions.txt` with one `id|product|quantity|unitPrice|date` line per transaction. The total is not saved, because it is calculated again on load.
- `loadTransactions` runs at start and reads the file line by line. Each line is split at `|`, checked like typed input, and added through the same `makeRoom` path. A bad line prints `WARNING: skipped bad line N`, and a missing file prints `No data file found, starting with no records.`
- Menu option 10 saves. Menu option 11 asks y/n and then loads the file again. Exit saves automatically. If the file cannot be written the program prints `ERROR: cannot write transactions.txt` and keeps running.

## Error handling

- IDs must be positive whole numbers and unique (`ERROR: Transaction ID 13 already exists`). Quantity must be a whole number above 0, and the unit price must be above 0.
- Dates must be real calendar dates in `YYYY-MM-DD` form, so `2026-02-30` and `2026-13-01` are rejected and the leap day `2024-02-29` is accepted.
- An unknown ID prints `ERROR: Transaction <id> not found`. An empty list prints `No transactions recorded.` instead of dividing by zero.
- A bad menu choice prints `ERROR: Invalid choice`. Each bad field cancels that operation without changing any record, and the end of input is treated as Exit.
- Testing: the program was compiled with `gcc -Wall -Wextra -Werror -pedantic -std=c99` on Ubuntu 24.04 and with clang on macOS, with no warnings. Every menu option and error above was run, along with save and restart, and valgrind reported no memory errors.

## Sample run

[`sample_run/output.txt`](sample_run/output.txt) shows two real runs. The first run loads 12 transactions and adds a 13th. It rejects a duplicate ID, a quantity of 0, a negative price and the date 2026-02-30, then accepts 2024-02-29. Next it updates a record and runs all 5 operations, all 3 filters, searches by ID, product and amount range, and all 4 sorts. It prints the report for Notebook (105.00) and for Scissors (no sales), deletes a record, cancels a delete, rejects bad menu choices, then saves and reloads. The second run starts again and loads the 13 saved records.
