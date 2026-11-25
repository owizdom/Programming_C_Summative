/*
 * sales_system.h
 * The includes, the constants, the struct, the three function pointer types and
 * every function of the Sales Transaction Processing and Analysis System.
 * main() is in sales_system.c.
 */

#ifndef SALES_SYSTEM_H
#define SALES_SYSTEM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

/* Constants */
#define DATA_FILE "transactions.txt"
#define LINE_SIZE 256        /* biggest line we read, input or file */
#define PRODUCT_SIZE 50      /* product name, with the end of string */
#define DATE_SIZE 11         /* YYYY-MM-DD, with the end of string */
#define START_CAPACITY 4     /* how many transactions the list holds at first */
#define MAX_ID 999999
#define MAX_QUANTITY 1000000
#define MAX_PRICE 1000000
#define MAX_FIELDS 6         /* most fields we split from one file line */

/* One sales transaction. total is always quantity * unitPrice, it is never typed. */
struct Transaction
{
    int id;
    char product[PRODUCT_SIZE];
    int quantity;
    double unitPrice;
    double total;
    char date[DATE_SIZE];
};

/* An operation on the whole list that prints its own result (menu 5). */
typedef void (*SalesOperation)(struct Transaction *list, int count);

/* A test on one transaction, given to filterTransactions (menu 6). Returns 1 for a match. */
typedef int (*Condition)(struct Transaction *t, double number, char *text);

/* Compares two transactions for sortTransactions (menu 8). Returns more than 0 if a must go after b. */
typedef int (*Compare)(struct Transaction *a, struct Transaction *b);

/* ------------------------------------------------------------------ */
/* Reading and checking input                                         */
/* ------------------------------------------------------------------ */

/* Cuts the newline (and carriage return) off the end of a text. */
void removeNewline(char *text)
{
    int length = (int)strlen(text);

    while (length > 0 && (text[length - 1] == '\n' || text[length - 1] == '\r'))
    {
        text[length - 1] = '\0';
        length--;
    }
}

/* Reads one line with fgets. Returns 0 at the end of the input, 1 otherwise. */
int readLine(FILE *file, char *buffer, int size)
{
    int ch;

    if (fgets(buffer, size, file) == NULL)
    {
        return 0;
    }

    /* no newline means the line was longer than the buffer: throw the rest away */
    if (strchr(buffer, '\n') == NULL)
    {
        ch = getc(file);
        while (ch != '\n' && ch != EOF)
        {
            ch = getc(file);
        }
    }

    removeNewline(buffer);
    return 1;
}

/* Turns a text into a whole number with strtol. Returns 0 if the whole text is not a number. */
int parseWholeNumber(const char *text, long *number)
{
    char *end;

    *number = strtol(text, &end, 10);
    if (end == text || *end != '\0')
    {
        return 0;
    }
    return 1;
}

/* Turns a text into a double with strtod. Returns 0 if the whole text is not a number. */
int parseDecimal(const char *text, double *number)
{
    char *end;

    *number = strtod(text, &end);
    if (end == text || *end != '\0')
    {
        return 0;
    }
    return 1;
}

/* Returns 1 if the text has only spaces (or nothing at all). */
int isBlank(const char *text)
{
    int i;

    for (i = 0; text[i] != '\0'; i++)
    {
        if (!isspace((unsigned char)text[i]))
        {
            return 0;
        }
    }
    return 1;
}

/* Checks a text: not empty, no '|' and it fits in an array of this size. */
int isGoodText(const char *text, int size)
{
    if (text[0] == '\0')
    {
        return 0;
    }
    if (strchr(text, '|') != NULL)
    {
        return 0;
    }
    if ((int)strlen(text) >= size)
    {
        return 0;
    }
    return 1;
}

/* Checks a quantity: a whole number from 1 up to the biggest allowed. */
int isGoodQuantity(long quantity)
{
    return quantity >= 1 && quantity <= MAX_QUANTITY;
}

/* Checks a unit price: above 0 and at most the biggest allowed. A nan fails too. */
int isGoodPrice(double price)
{
    return price > 0 && price <= MAX_PRICE;
}

/* Returns 1 if the year is a leap year. */
int isLeapYear(int year)
{
    if (year % 400 == 0)
    {
        return 1;
    }
    if (year % 100 == 0)
    {
        return 0;
    }
    return year % 4 == 0;
}

/* Returns how many days a month (1 to 12) has in a year. */
int daysInMonth(int year, int month)
{
    int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month == 2 && isLeapYear(year))
    {
        return 29;
    }
    return days[month - 1];
}

/* Checks a date written as YYYY-MM-DD: a real calendar date in the years 2000 to 2099. */
int isGoodDate(const char *text)
{
    int year;
    int month;
    int day;
    int i;

    /* ten characters: digits everywhere except a '-' at position 4 and 7 */
    if (strlen(text) != 10)
    {
        return 0;
    }
    for (i = 0; i < 10; i++)
    {
        if (i == 4 || i == 7)
        {
            if (text[i] != '-')
            {
                return 0;
            }
        }
        else if (!isdigit((unsigned char)text[i]))
        {
            return 0;
        }
    }

    if (sscanf(text, "%d-%d-%d", &year, &month, &day) != 3)
    {
        return 0;
    }
    if (year < 2000 || year > 2099 || month < 1 || month > 12)
    {
        return 0;
    }
    return day >= 1 && day <= daysInMonth(year, month);
}

/* Prints the prompt and reads one line. Returns 0 at the end of the input. */
int askLine(const char *prompt, char *line, int size)
{
    printf("%s", prompt);
    return readLine(stdin, line, size);
}

/* Asks for a text and validates it. Returns 0 on a bad text (with an ERROR) or at the end of input. */
int askText(const char *prompt, const char *label, char *result, int size)
{
    char line[LINE_SIZE];

    if (!askLine(prompt, line, sizeof(line)))
    {
        return 0;
    }
    if (isBlank(line) || !isGoodText(line, size))
    {
        printf("ERROR: %s must not be empty, must not contain '|' and must have at most %d characters\n",
               label, size - 1);
        return 0;
    }
    strcpy(result, line);
    return 1;
}

/* Asks for a whole number between min and max. Returns 0 on a bad number (with an ERROR) or at the end of input. */
int askWholeNumber(const char *prompt, const char *label, int min, int max, int *result)
{
    char line[LINE_SIZE];
    long number;

    if (!askLine(prompt, line, sizeof(line)))
    {
        return 0;
    }
    if (!parseWholeNumber(line, &number) || number < min || number > max)
    {
        printf("ERROR: %s must be a whole number from %d to %d\n", label, min, max);
        return 0;
    }
    *result = (int)number;
    return 1;
}

/* Asks for a quantity. Returns 0 on a bad quantity (with an ERROR) or at the end of input. */
int askQuantity(const char *prompt, int *result)
{
    char line[LINE_SIZE];
    long number;

    if (!askLine(prompt, line, sizeof(line)))
    {
        return 0;
    }
    if (!parseWholeNumber(line, &number) || !isGoodQuantity(number))
    {
        printf("ERROR: Quantity must be greater than 0 (whole number, at most %d)\n", MAX_QUANTITY);
        return 0;
    }
    *result = (int)number;
    return 1;
}

/* Asks for a unit price. Returns 0 on a bad price (with an ERROR) or at the end of input. */
int askPrice(double *result)
{
    char line[LINE_SIZE];

    if (!askLine("Unit price: ", line, sizeof(line)))
    {
        return 0;
    }
    if (!parseDecimal(line, result) || !isGoodPrice(*result))
    {
        printf("ERROR: Unit price must be greater than 0 (at most %d)\n", MAX_PRICE);
        return 0;
    }
    return 1;
}

/* Asks for any number (an amount for a filter or a search). Returns 0 on a bad number or at the end of input. */
int askAmount(const char *prompt, double *result)
{
    char line[LINE_SIZE];

    if (!askLine(prompt, line, sizeof(line)))
    {
        return 0;
    }
    if (!parseDecimal(line, result))
    {
        printf("ERROR: Amount must be a number\n");
        return 0;
    }
    return 1;
}

/* Asks for a date. Returns 0 on a bad date (with an ERROR) or at the end of input. */
int askDate(char *result)
{
    char line[LINE_SIZE];

    if (!askLine("Date (YYYY-MM-DD): ", line, sizeof(line)))
    {
        return 0;
    }
    if (!isGoodDate(line))
    {
        printf("ERROR: Invalid date\n");
        return 0;
    }
    strcpy(result, line);
    return 1;
}

/* Asks a y/n question. Sets yes to 1 for y or Y. Returns 0 at the end of input. */
int askConfirm(const char *prompt, int *yes)
{
    char line[LINE_SIZE];

    if (!askLine(prompt, line, sizeof(line)))
    {
        return 0;
    }
    *yes = (line[0] == 'y' || line[0] == 'Y') && line[1] == '\0';
    return 1;
}

/* Shows the menu, reads the choice. Returns 0 for exit (or end of input), -1 for a bad choice, else 1 to 11. */
int readMenuChoice(void)
{
    char line[LINE_SIZE];
    long number;

    printf("\n===== SALES TRANSACTION MANAGEMENT SYSTEM =====\n\n");
    printf("1. Add New Transaction\n");
    printf("2. Display All Transactions\n");
    printf("3. Update Transaction\n");
    printf("4. Delete Transaction\n");
    printf("5. Process Sales Data\n");
    printf("6. Filter Transactions (Callbacks)\n");
    printf("7. Search Transactions\n");
    printf("8. Sort Transactions\n");
    printf("9. Generate Sales Report\n");
    printf("10. Save Transactions\n");
    printf("11. Load Transactions\n");
    printf("0. Exit\n");

    if (!askLine("Enter your choice: ", line, sizeof(line)))
    {
        return 0;
    }
    if (!parseWholeNumber(line, &number) || number < 0 || number > 11)
    {
        printf("ERROR: Invalid choice\n");
        return -1;
    }
    return (int)number;
}

/* ------------------------------------------------------------------ */
/* Small helpers                                                      */
/* ------------------------------------------------------------------ */

/* Copies a text into result in lower case. */
void toLowerText(const char *text, char *result)
{
    int i = 0;

    while (text[i] != '\0')
    {
        result[i] = (char)tolower((unsigned char)text[i]);
        i++;
    }
    result[i] = '\0';
}

/* Compares two texts ignoring upper/lower case. Negative, 0 or positive like strcmp. */
int compareText(const char *a, const char *b)
{
    int i = 0;
    int x;
    int y;

    while (a[i] != '\0' && b[i] != '\0')
    {
        x = tolower((unsigned char)a[i]);
        y = tolower((unsigned char)b[i]);
        if (x != y)
        {
            return x - y;
        }
        i++;
    }
    return tolower((unsigned char)a[i]) - tolower((unsigned char)b[i]);
}

/* Returns 1 if part is inside text, ignoring upper/lower case. */
int containsText(const char *text, const char *part)
{
    char lowerText[LINE_SIZE];
    char lowerPart[LINE_SIZE];

    toLowerText(text, lowerText);
    toLowerText(part, lowerPart);
    return strstr(lowerText, lowerPart) != NULL;
}

/* Looks for a transaction id in the list. Returns its position, or -1 if it is not there. */
int findTransactionIndex(const struct Transaction *list, int count, int id)
{
    int i;

    for (i = 0; i < count; i++)
    {
        if (list[i].id == id)
        {
            return i;
        }
    }
    return -1;
}

/* Prints a message and returns 1 when there are no transactions. Returns 0 otherwise. */
int listIsEmpty(int count)
{
    if (count == 0)
    {
        printf("No transactions recorded.\n");
        return 1;
    }
    return 0;
}

/* Adds up the total of every transaction. */
double sumTotals(const struct Transaction *list, int count)
{
    double sum = 0;
    int i;

    for (i = 0; i < count; i++)
    {
        sum += list[i].total;
    }
    return sum;
}

/* Adds up the quantity of every transaction. */
long sumUnits(const struct Transaction *list, int count)
{
    long units = 0;
    int i;

    for (i = 0; i < count; i++)
    {
        units += list[i].quantity;
    }
    return units;
}

/* Returns the position of the transaction with the biggest total (the first one if there is a tie). */
int indexOfHighest(const struct Transaction *list, int count)
{
    int best = 0;
    int i;

    for (i = 1; i < count; i++)
    {
        if (list[i].total > list[best].total)
        {
            best = i;
        }
    }
    return best;
}

/* Returns the position of the transaction with the smallest total (the first one if there is a tie). */
int indexOfLowest(const struct Transaction *list, int count)
{
    int best = 0;
    int i;

    for (i = 1; i < count; i++)
    {
        if (list[i].total < list[best].total)
        {
            best = i;
        }
    }
    return best;
}

/* ------------------------------------------------------------------ */
/* Memory and the list                                                */
/* ------------------------------------------------------------------ */

/* Makes room for one more transaction. The first time it uses calloc for START_CAPACITY
   transactions, after that it doubles the capacity with realloc when the list is full.
   If memory runs out it prints an ERROR, keeps the old list and returns 0. */
int makeRoom(struct Transaction **list, int count, int *capacity)
{
    struct Transaction *items = *list;
    struct Transaction *bigger;
    int newCapacity;

    if (items == NULL)
    {
        items = calloc(START_CAPACITY, sizeof(struct Transaction));
        if (items == NULL)
        {
            printf("ERROR: out of memory\n");
            return 0;
        }
        *list = items;
        *capacity = START_CAPACITY;
        return 1;
    }

    if (count < *capacity)
    {
        return 1;
    }

    newCapacity = *capacity * 2;
    bigger = realloc(items, newCapacity * sizeof(struct Transaction));
    if (bigger == NULL)
    {
        printf("ERROR: out of memory\n");
        return 0;
    }
    *list = bigger;
    *capacity = newCapacity;
    return 1;
}

/* Rounds an amount to whole cents. 3 x 8.95 is 26.849999... inside the computer, and this
   makes it exactly 26.85, the number the user sees. The filter and the amount search compare
   this rounded amount, so they agree with what is printed. The stored total is not rounded. */
double roundToCents(double amount)
{
    long long cents = (long long)(amount * 100 + 0.5);
    return cents / 100.0;
}

/* Puts the five typed fields into a transaction and calculates its total. */
void fillTransaction(struct Transaction *t, int id, const char *product, int quantity,
                     double unitPrice, const char *date)
{
    t->id = id;
    strcpy(t->product, product);
    t->quantity = quantity;
    t->unitPrice = unitPrice;
    t->total = quantity * unitPrice;
    strcpy(t->date, date);
}

/* Adds one transaction at the end of the list, growing the list if it is full.
   Returns 0 if memory runs out. */
int addTransaction(struct Transaction **list, int *count, int *capacity, int id,
                   const char *product, int quantity, double unitPrice, const char *date)
{
    struct Transaction *items;

    if (!makeRoom(list, *count, capacity))
    {
        return 0;
    }
    items = *list;
    fillTransaction(&items[*count], id, product, quantity, unitPrice, date);
    (*count)++;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Add, display, update, delete                                       */
/* ------------------------------------------------------------------ */

/* Asks for product, quantity, unit price and date (used by add and update).
   Returns 0 as soon as one answer is bad. */
int askDetails(char *product, int *quantity, double *unitPrice, char *date)
{
    if (!askText("Product name: ", "Product name", product, PRODUCT_SIZE))
    {
        return 0;
    }
    if (!askQuantity("Quantity: ", quantity))
    {
        return 0;
    }
    if (!askPrice(unitPrice))
    {
        return 0;
    }
    return askDate(date);
}

/* Menu 1: asks for the details of a new transaction and adds it. */
void addNewTransaction(struct Transaction **list, int *count, int *capacity)
{
    int id;
    int quantity;
    double unitPrice;
    char product[PRODUCT_SIZE];
    char date[DATE_SIZE];

    if (!askWholeNumber("Transaction ID: ", "Transaction ID", 1, MAX_ID, &id))
    {
        return;
    }
    if (findTransactionIndex(*list, *count, id) != -1)
    {
        printf("ERROR: Transaction ID %d already exists\n", id);
        return;
    }
    if (!askDetails(product, &quantity, &unitPrice, date))
    {
        return;
    }

    if (addTransaction(list, count, capacity, id, product, quantity, unitPrice, date))
    {
        printf("Transaction %d added.\n", id);
    }
}

/* Prints the column titles of the transaction table. */
void printHeader(void)
{
    printf("%-7s %-22s %8s %12s %14s  %s\n", "ID", "Product", "Quantity", "Unit Price", "Total", "Date");
}

/* Prints one row of the transaction table. */
void printRow(const struct Transaction *t)
{
    printf("%-7d %-22s %8d %12.2f %14.2f  %s\n", t->id, t->product, t->quantity, t->unitPrice,
           t->total, t->date);
}

/* Menu 2 (and after a sort): prints every transaction. */
void displayAllTransactions(const struct Transaction *list, int count)
{
    int i;

    if (listIsEmpty(count))
    {
        return;
    }
    printHeader();
    for (i = 0; i < count; i++)
    {
        printRow(&list[i]);
    }
}

/* Menu 3: replaces the details of a transaction. Nothing changes if one answer is bad. */
void updateTransaction(struct Transaction *list, int count)
{
    int id;
    int index;
    int quantity;
    double unitPrice;
    char product[PRODUCT_SIZE];
    char date[DATE_SIZE];

    if (!askWholeNumber("Transaction ID: ", "Transaction ID", 1, MAX_ID, &id))
    {
        return;
    }
    index = findTransactionIndex(list, count, id);
    if (index == -1)
    {
        printf("ERROR: Transaction %d not found\n", id);
        return;
    }
    if (!askDetails(product, &quantity, &unitPrice, date))
    {
        return;
    }

    fillTransaction(&list[index], id, product, quantity, unitPrice, date);
    printf("Transaction %d updated.\n", id);
}

/* Menu 4: deletes a transaction after a y/n question. The later ones move up one place. */
void deleteTransaction(struct Transaction *list, int *count)
{
    int id;
    int index;
    int yes;
    int i;

    if (!askWholeNumber("Transaction ID: ", "Transaction ID", 1, MAX_ID, &id))
    {
        return;
    }
    index = findTransactionIndex(list, *count, id);
    if (index == -1)
    {
        printf("ERROR: Transaction %d not found\n", id);
        return;
    }
    if (!askConfirm("Delete this transaction? (y/n): ", &yes))
    {
        return;
    }
    if (!yes)
    {
        printf("Cancelled.\n");
        return;
    }

    for (i = index; i < *count - 1; i++)
    {
        list[i] = list[i + 1];
    }
    (*count)--;
    printf("Transaction %d deleted.\n", id);
}

/* ------------------------------------------------------------------ */
/* Process sales data: function pointers                              */
/* ------------------------------------------------------------------ */

/* Operation 1: prints the total revenue. */
void totalRevenue(struct Transaction *list, int count)
{
    printf("Total revenue: %.2f\n", sumTotals(list, count));
}

/* Operation 2: prints the average transaction value. processSalesData has checked that count is not 0. */
void averageValue(struct Transaction *list, int count)
{
    printf("Average transaction value: %.2f\n", sumTotals(list, count) / count);
}

/* Operation 3: prints the transaction with the highest total. */
void highestTransaction(struct Transaction *list, int count)
{
    int i = indexOfHighest(list, count);

    printf("Highest-value transaction: ID %d, %s, %.2f\n", list[i].id, list[i].product, list[i].total);
}

/* Operation 4: prints the transaction with the lowest total. */
void lowestTransaction(struct Transaction *list, int count)
{
    int i = indexOfLowest(list, count);

    printf("Lowest-value transaction: ID %d, %s, %.2f\n", list[i].id, list[i].product, list[i].total);
}

/* Operation 5: prints the total number of units sold. */
void totalUnits(struct Transaction *list, int count)
{
    printf("Total units sold: %ld\n", sumUnits(list, count));
}

/* Menu 5: the user picks an operation 1 to 5 and it is called through the operations array. */
void processSalesData(struct Transaction *list, int count)
{
    SalesOperation operations[5] = {totalRevenue, averageValue, highestTransaction,
                                    lowestTransaction, totalUnits};
    int choice;

    if (listIsEmpty(count))
    {
        return;
    }
    printf("1. Total revenue\n");
    printf("2. Average transaction value\n");
    printf("3. Highest-value transaction\n");
    printf("4. Lowest-value transaction\n");
    printf("5. Total units sold\n");
    if (!askWholeNumber("Choose an operation (1-5): ", "Operation", 1, 5, &choice))
    {
        return;
    }

    operations[choice - 1](list, count);
}

/* ------------------------------------------------------------------ */
/* Filter transactions: callback functions                            */
/* ------------------------------------------------------------------ */

/* Callback: 1 if the total of the transaction is above number. The text is not used here.
   (void) tells the compiler that we know a parameter is not used. */
int isAboveAmount(struct Transaction *t, double number, char *text)
{
    (void)text;
    return roundToCents(t->total) > number;
}

/* Callback: 1 if the product name contains the text, ignoring upper/lower case. */
int hasProduct(struct Transaction *t, double number, char *text)
{
    (void)number;
    return containsText(t->product, text);
}

/* Callback: 1 if the quantity of the transaction is at least number. */
int hasQuantityAtLeast(struct Transaction *t, double number, char *text)
{
    (void)text;
    return t->quantity >= number;
}

/* Prints every transaction for which condition returns 1. The condition is a callback:
   this function calls it for each transaction. Returns how many matched. */
int filterTransactions(struct Transaction *list, int count, Condition condition, double number, char *text)
{
    int matched = 0;
    int i;

    printHeader();
    for (i = 0; i < count; i++)
    {
        if (condition(&list[i], number, text))
        {
            printRow(&list[i]);
            matched++;
        }
    }
    return matched;
}

/* Menu 6: the user picks a filter and the matching callback is passed to filterTransactions. */
void filterMenu(struct Transaction *list, int count)
{
    int kind;
    int quantity;
    int matched;
    double number = 0;
    char text[PRODUCT_SIZE] = "";
    Condition condition = isAboveAmount;

    if (listIsEmpty(count))
    {
        return;
    }
    printf("1. Total above an amount\n");
    printf("2. Product contains a text\n");
    printf("3. Quantity at least a number\n");
    if (!askWholeNumber("Choose a filter (1-3): ", "Filter", 1, 3, &kind))
    {
        return;
    }

    if (kind == 1)
    {
        if (!askAmount("Show totals above: ", &number))
        {
            return;
        }
    }
    else if (kind == 2)
    {
        if (!askText("Product contains: ", "Product text", text, PRODUCT_SIZE))
        {
            return;
        }
        condition = hasProduct;
    }
    else
    {
        if (!askQuantity("Quantity at least: ", &quantity))
        {
            return;
        }
        number = quantity;
        condition = hasQuantityAtLeast;
    }

    matched = filterTransactions(list, count, condition, number, text);
    printf("%d transaction(s) matched.\n", matched);
}

/* ------------------------------------------------------------------ */
/* Search                                                             */
/* ------------------------------------------------------------------ */

/* Prints how many transactions a search found. */
void printFound(int found)
{
    if (found == 0)
    {
        printf("No matching transactions found.\n");
    }
    else
    {
        printf("%d transaction(s) found.\n", found);
    }
}

/* Search by ID: shows the one transaction with that id. */
void searchById(const struct Transaction *list, int count)
{
    int id;
    int index;

    if (!askWholeNumber("Transaction ID: ", "Transaction ID", 1, MAX_ID, &id))
    {
        return;
    }
    index = findTransactionIndex(list, count, id);
    if (index == -1)
    {
        printFound(0);
        return;
    }
    printHeader();
    printRow(&list[index]);
    printFound(1);
}

/* Search by product: shows every transaction whose product contains the text, ignoring upper/lower case. */
void searchByProduct(const struct Transaction *list, int count)
{
    char text[PRODUCT_SIZE];
    int found = 0;
    int i;

    if (!askText("Product contains: ", "Product text", text, PRODUCT_SIZE))
    {
        return;
    }
    printHeader();
    for (i = 0; i < count; i++)
    {
        if (containsText(list[i].product, text))
        {
            printRow(&list[i]);
            found++;
        }
    }
    printFound(found);
}

/* Search by amount: shows every transaction with minimum <= total <= maximum. */
void searchByAmount(const struct Transaction *list, int count)
{
    double minimum;
    double maximum;
    int found = 0;
    int i;

    if (!askAmount("Minimum amount: ", &minimum))
    {
        return;
    }
    if (!askAmount("Maximum amount: ", &maximum))
    {
        return;
    }
    if (maximum < minimum)
    {
        printf("ERROR: Maximum must not be less than minimum\n");
        return;
    }

    printHeader();
    for (i = 0; i < count; i++)
    {
        if (roundToCents(list[i].total) >= minimum && roundToCents(list[i].total) <= maximum)
        {
            printRow(&list[i]);
            found++;
        }
    }
    printFound(found);
}

/* Menu 7: the user picks how to search. */
void searchTransactions(const struct Transaction *list, int count)
{
    int type;

    if (listIsEmpty(count))
    {
        return;
    }
    printf("1. By ID\n");
    printf("2. By product name\n");
    printf("3. By amount range\n");
    if (!askWholeNumber("Search by (1-3): ", "Search type", 1, 3, &type))
    {
        return;
    }

    if (type == 1)
    {
        searchById(list, count);
    }
    else if (type == 2)
    {
        searchByProduct(list, count);
    }
    else
    {
        searchByAmount(list, count);
    }
}

/* ------------------------------------------------------------------ */
/* Sort: comparison callbacks and bubble sort                         */
/* ------------------------------------------------------------------ */

/* Compare callback: by id, lowest first. */
int compareById(struct Transaction *a, struct Transaction *b)
{
    return a->id - b->id;
}

/* Compare callback: by product name, A to Z, ignoring upper/lower case. */
int compareByProduct(struct Transaction *a, struct Transaction *b)
{
    return compareText(a->product, b->product);
}

/* Compare callback: by total amount, lowest first. */
int compareByAmountAsc(struct Transaction *a, struct Transaction *b)
{
    if (a->total < b->total)
    {
        return -1;
    }
    if (a->total > b->total)
    {
        return 1;
    }
    return 0;
}

/* Compare callback: by total amount, highest first (the same comparison with a and b swapped). */
int compareByAmountDesc(struct Transaction *a, struct Transaction *b)
{
    return compareByAmountAsc(b, a);
}

/* Bubble sort. It calls the compare callback for two neighbours and swaps them
   when compare says the first must go after the second. */
void sortTransactions(struct Transaction *list, int count, Compare compare)
{
    struct Transaction temp;
    int i;
    int j;

    for (i = 0; i < count - 1; i++)
    {
        for (j = 0; j < count - 1 - i; j++)
        {
            if (compare(&list[j], &list[j + 1]) > 0)
            {
                temp = list[j];
                list[j] = list[j + 1];
                list[j + 1] = temp;
            }
        }
    }
}

/* Menu 8: the user picks the sort key, the list is sorted and then displayed. */
void sortMenu(struct Transaction *list, int count)
{
    Compare comparers[4] = {compareById, compareByProduct, compareByAmountAsc, compareByAmountDesc};
    int key;

    if (listIsEmpty(count))
    {
        return;
    }
    printf("1. ID\n");
    printf("2. Product name (A-Z)\n");
    printf("3. Total amount, lowest first\n");
    printf("4. Total amount, highest first\n");
    if (!askWholeNumber("Sort by (1-4): ", "Sort key", 1, 4, &key))
    {
        return;
    }

    sortTransactions(list, count, comparers[key - 1]);
    displayAllTransactions(list, count);
}

/* ------------------------------------------------------------------ */
/* Report                                                             */
/* ------------------------------------------------------------------ */

/* Prints the revenue of one product: the sum of the totals whose product is exactly
   the typed name, ignoring upper/lower case. */
void printProductRevenue(const struct Transaction *list, int count, const char *product)
{
    double revenue = 0;
    int found = 0;
    int i;

    for (i = 0; i < count; i++)
    {
        if (compareText(list[i].product, product) == 0)
        {
            revenue += list[i].total;
            found++;
        }
    }

    if (found == 0)
    {
        printf("Revenue for %s: 0.00 (no sales found)\n", product);
    }
    else
    {
        printf("Revenue for %s: %.2f\n", product, revenue);
    }
}

/* Menu 9: asks for a product, then prints the sales report. */
void generateReport(const struct Transaction *list, int count)
{
    char product[PRODUCT_SIZE];
    double total;

    if (listIsEmpty(count))
    {
        return;
    }
    if (!askText("Product for the revenue line: ", "Product name", product, PRODUCT_SIZE))
    {
        return;
    }

    total = sumTotals(list, count);
    printf("Total transactions: %d\n", count);
    printf("Total revenue: %.2f\n", total);
    printf("Average transaction value: %.2f\n", total / count);
    printf("Highest transaction value: %.2f\n", list[indexOfHighest(list, count)].total);
    printf("Lowest transaction value: %.2f\n", list[indexOfLowest(list, count)].total);
    printf("Total quantity sold: %ld\n", sumUnits(list, count));
    printProductRevenue(list, count, product);
}

/* ------------------------------------------------------------------ */
/* Files                                                              */
/* ------------------------------------------------------------------ */

/* Menu 10 and exit: writes all transactions to transactions.txt, one per line.
   The unit price is written with up to 15 digits, so a typed price loads back the same.
   Returns 1 when the file was written. */
int saveTransactions(const struct Transaction *list, int count)
{
    FILE *file;
    int i;

    file = fopen(DATA_FILE, "w");
    if (file == NULL)
    {
        printf("ERROR: cannot write %s\n", DATA_FILE);
        return 0;
    }

    for (i = 0; i < count; i++)
    {
        fprintf(file, "%d|%s|%d|%.15g|%s\n", list[i].id, list[i].product, list[i].quantity,
                list[i].unitPrice, list[i].date);
    }

    if (fclose(file) != 0)
    {
        printf("ERROR: cannot write %s\n", DATA_FILE);
        return 0;
    }
    printf("Records saved to %s\n", DATA_FILE);
    return 1;
}

/* Menu 10: saves the transactions. If transactions.txt could not be read at the start,
   it asks first, because saving replaces everything that is in that file. */
void saveMenu(const struct Transaction *list, int count, int *fileReadable)
{
    int yes;

    if (*fileReadable == 0)
    {
        if (!askConfirm("transactions.txt could not be read. Replace it with the records in memory? (y/n): ", &yes))
        {
            return;
        }
        if (!yes)
        {
            printf("Cancelled.\n");
            return;
        }
    }
    if (saveTransactions(list, count))
    {
        *fileReadable = 1;
    }
}

/* Splits a line at every '|' (the '|' becomes an end of string). Returns the number of fields. */
int splitLine(char *line, char *fields[], int maxFields)
{
    int number = 0;
    char *p = line;

    fields[number] = p;
    number++;
    while (*p != '\0')
    {
        if (*p == '|' && number < maxFields)
        {
            *p = '\0';
            fields[number] = p + 1;
            number++;
        }
        p++;
    }
    return number;
}

/* Reads one line of the file (id|product|quantity|unitPrice|date) and adds it.
   The total is calculated, not read. Returns 0 if the line is bad. */
int loadLine(char *line, struct Transaction **list, int *count, int *capacity)
{
    char *fields[MAX_FIELDS];
    long id;
    long quantity;
    double unitPrice;

    if (splitLine(line, fields, MAX_FIELDS) != 5)
    {
        return 0;
    }
    if (!parseWholeNumber(fields[0], &id) || id < 1 || id > MAX_ID)
    {
        return 0;
    }
    if (findTransactionIndex(*list, *count, (int)id) != -1)
    {
        return 0;
    }
    if (!isGoodText(fields[1], PRODUCT_SIZE))
    {
        return 0;
    }
    if (!parseWholeNumber(fields[2], &quantity) || !isGoodQuantity(quantity))
    {
        return 0;
    }
    if (!parseDecimal(fields[3], &unitPrice) || !isGoodPrice(unitPrice))
    {
        return 0;
    }
    if (!isGoodDate(fields[4]))
    {
        return 0;
    }

    return addTransaction(list, count, capacity, (int)id, fields[1], (int)quantity, unitPrice, fields[4]);
}

/* Reads transactions.txt into a new list. Bad lines are skipped with a warning.
   Returns 1 when it worked: the new list then replaces the old one.
   Returns 0 when the file does not exist and -1 when it cannot be read.
   In both of those cases the old list is not changed. */
int readTransactionFile(struct Transaction **list, int *count, int *capacity)
{
    FILE *file;
    char line[LINE_SIZE];
    int lineNumber = 0;
    struct Transaction *newList = NULL;
    int newCount = 0;
    int newCapacity = 0;

    file = fopen(DATA_FILE, "r");
    if (file == NULL)
    {
        /* errno says why fopen failed. ENOENT means the file does not exist. */
        if (errno == ENOENT)
        {
            return 0;
        }
        return -1;
    }

    while (readLine(file, line, sizeof(line)))
    {
        lineNumber++;
        if (line[0] != '\0' && !loadLine(line, &newList, &newCount, &newCapacity))
        {
            printf("WARNING: skipped bad line %d\n", lineNumber);
        }
    }

    /* readLine also stops on a read error. ferror tells us if that happened. */
    if (ferror(file))
    {
        fclose(file);
        free(newList);
        return -1;
    }
    fclose(file);

    free(*list);
    *list = newList;
    *count = newCount;
    *capacity = newCapacity;
    printf("Loaded %d records from %s.\n", *count, DATA_FILE);
    return 1;
}

/* Loads transactions.txt when the program starts. A missing file is not an error.
   Returns 0 if the file exists but cannot be read, so that exit does not overwrite it. */
int loadTransactions(struct Transaction **list, int *count, int *capacity)
{
    int result = readTransactionFile(list, count, capacity);

    if (result == 0)
    {
        printf("No data file found, starting with no records.\n");
    }
    if (result == -1)
    {
        printf("ERROR: cannot read %s\n", DATA_FILE);
        return 0;
    }
    return 1;
}

/* Menu 11: after a y/n question, loads the saved transactions again. Unsaved changes are lost.
   Returns 1 when the file was loaded. */
int reloadTransactions(struct Transaction **list, int *count, int *capacity)
{
    int yes;

    if (!askConfirm("Load the saved transactions? Unsaved changes will be lost (y/n): ", &yes))
    {
        return 0;
    }
    if (!yes)
    {
        printf("Cancelled.\n");
        return 0;
    }

    if (readTransactionFile(list, count, capacity) != 1)
    {
        printf("ERROR: cannot read %s\n", DATA_FILE);
        return 0;
    }
    return 1;
}

#endif
