/*
 * Project: Sales Transaction Processing and Analysis System
 * Author:  Wisdom Okechukwu
 *
 * What it does: keeps the sales transactions of a small business in memory.
 * You can add, display, update and delete transactions, process the sales data
 * with function pointers, filter with callbacks, search, sort, and print a sales
 * report. The transactions are loaded from transactions.txt when the program
 * starts and saved when you exit.
 *
 * How to compile:
 *   gcc -Wall -Wextra -pedantic -std=c99 *.c -o sales_system
 *
 * All the functions are in sales_system.h. This file only has main().
 */

#include "sales_system.h"

int main(void)
{
    struct Transaction *list = NULL; /* the transactions, allocated with calloc and grown with realloc */
    int count = 0;                   /* how many transactions are in the list */
    int capacity = 0;                /* how many transactions fit before the list must grow */
    int choice = -1;
    int fileReadable;                /* 0 if transactions.txt exists but could not be read */

    fileReadable = loadTransactions(&list, &count, &capacity);

    while (choice != 0)
    {
        choice = readMenuChoice();

        switch (choice)
        {
        case 1:
            addNewTransaction(&list, &count, &capacity);
            break;
        case 2:
            displayAllTransactions(list, count);
            break;
        case 3:
            updateTransaction(list, count);
            break;
        case 4:
            deleteTransaction(list, &count);
            break;
        case 5:
            processSalesData(list, count);
            break;
        case 6:
            filterMenu(list, count);
            break;
        case 7:
            searchTransactions(list, count);
            break;
        case 8:
            sortMenu(list, count);
            break;
        case 9:
            generateReport(list, count);
            break;
        case 10:
            saveMenu(list, count, &fileReadable);
            break;
        case 11:
            if (reloadTransactions(&list, &count, &capacity))
            {
                fileReadable = 1;
            }
            break;
        default:
            /* 0 means exit, -1 means a bad choice that was already reported */
            break;
        }
    }

    /* Save on exit, but never overwrite a file we could not read at the start. */
    if (fileReadable)
    {
        saveTransactions(list, count);
    }
    else
    {
        printf("%s was not overwritten because it could not be read.\n", DATA_FILE);
    }
    free(list);
    return 0;
}
