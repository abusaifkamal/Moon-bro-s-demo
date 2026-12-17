/*
 * Bookshop Management System
 * Manages book inventory, sales and billing.
 * Data is stored in inventory.dat; the latest bill is saved in last_bill.txt.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_BOOKS 100
#define TITLE_LEN 100
#define AUTHOR_LEN 60
#define DATA_FILE "inventory.dat"
#define BILL_FILE "last_bill.txt"

typedef struct {
    int id;
    char title[TITLE_LEN];
    char author[AUTHOR_LEN];
    double price;
    int stock;
} Book;

Book inventory[MAX_BOOKS];
int bookCount = 0;

/* Remove the rest of an input line if it did not fit in the buffer. */
void discardRestOfLine(const char *buf) {
    if (strchr(buf, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* discard */
        }
    }
}

void readLine(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    discardRestOfLine(buf);
    buf[strcspn(buf, "\n")] = '\0';
}

int readInt(const char *prompt, int min, int max) {
    char line[64];
    int value;

    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof line, stdin) == NULL) {
            exit(0);
        }
        discardRestOfLine(line);
        if (sscanf(line, "%d", &value) == 1 && value >= min && value <= max) {
            return value;
        }
        printf("  Invalid input. Enter a number between %d and %d.\n", min, max);
    }
}

double readPrice(const char *prompt) {
    char line[64];
    double value;

    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof line, stdin) == NULL) {
            exit(0);
        }
        discardRestOfLine(line);
        if (sscanf(line, "%lf", &value) == 1 && value > 0) {
            return value;
        }
        printf("  Invalid price. Enter a positive number.\n");
    }
}

int findBookById(int id) {
    for (int i = 0; i < bookCount; i++) {
        if (inventory[i].id == id) {
            return i;
        }
    }
    return -1;
}

int nextId(void) {
    int maxId = 0;
    for (int i = 0; i < bookCount; i++) {
        if (inventory[i].id > maxId) {
            maxId = inventory[i].id;
        }
    }
    return maxId + 1;
}

/* File format: count, followed by id|title|author|price|stock per line. */
int saveInventory(void) {
    FILE *fp = fopen(DATA_FILE, "w");
    if (fp == NULL) {
        printf("Error: could not open %s for writing.\n", DATA_FILE);
        return 0;
    }

    fprintf(fp, "%d\n", bookCount);
    for (int i = 0; i < bookCount; i++) {
        fprintf(fp, "%d|%s|%s|%.2f|%d\n",
                inventory[i].id,
                inventory[i].title,
                inventory[i].author,
                inventory[i].price,
                inventory[i].stock);
    }

    fclose(fp);
    return 1;
}

int loadInventory(void) {
    FILE *fp = fopen(DATA_FILE, "r");
    if (fp == NULL) {
        return 0; /* No saved file yet. */
    }

    int count;
    if (fscanf(fp, "%d\n", &count) != 1 || count < 0 || count > MAX_BOOKS) {
        fclose(fp);
        return 0;
    }

    bookCount = 0;
    char line[300];
    while (bookCount < count && fgets(line, sizeof line, fp) != NULL) {
        line[strcspn(line, "\n")] = '\0';

        char *id = strtok(line, "|");
        char *title = strtok(NULL, "|");
        char *author = strtok(NULL, "|");
        char *price = strtok(NULL, "|");
        char *stock = strtok(NULL, "|");
        if (id == NULL || title == NULL || author == NULL ||
            price == NULL || stock == NULL) {
            continue;
        }

        Book book;
        book.id = atoi(id);
        strncpy(book.title, title, TITLE_LEN - 1);
        book.title[TITLE_LEN - 1] = '\0';
        strncpy(book.author, author, AUTHOR_LEN - 1);
        book.author[AUTHOR_LEN - 1] = '\0';
        book.price = atof(price);
        book.stock = atoi(stock);
        inventory[bookCount++] = book;
    }

    fclose(fp);
    return 1;
}

void addBook(void) {
    if (bookCount >= MAX_BOOKS) {
        printf("Inventory is full (%d books).\n", MAX_BOOKS);
        return;
    }

    Book book;
    book.id = nextId();
    readLine("Title  : ", book.title, TITLE_LEN);
    readLine("Author : ", book.author, AUTHOR_LEN);

    if (book.title[0] == '\0' || book.author[0] == '\0') {
        printf("Title and author cannot be empty. Book not added.\n");
        return;
    }
    if (strchr(book.title, '|') != NULL || strchr(book.author, '|') != NULL) {
        printf("The '|' character is not allowed. Book not added.\n");
        return;
    }

    book.price = readPrice("Price  : ");
    book.stock = readInt("Stock  : ", 0, 100000);
    inventory[bookCount++] = book;
    printf("Book added with ID %d.\n", book.id);
}

void displayBooks(void) {
    if (bookCount == 0) {
        printf("No books in inventory.\n");
        return;
    }

    printf("\n%-5s %-30s %-20s %10s %7s\n",
           "ID", "Title", "Author", "Price", "Stock");
    printf("--------------------------------------------------------------------------\n");
    for (int i = 0; i < bookCount; i++) {
        printf("%-5d %-30.30s %-20.20s %10.2f %7d\n",
               inventory[i].id,
               inventory[i].title,
               inventory[i].author,
               inventory[i].price,
               inventory[i].stock);
    }
}

/* Reduce the stock after a sale. Return 1 on success, otherwise 0. */
int updateStock(int index, int quantity) {
    if (index < 0 || index >= bookCount || quantity <= 0 ||
        inventory[index].stock < quantity) {
        return 0;
    }
    inventory[index].stock -= quantity;
    return 1;
}

void generateBill(void) {
    if (bookCount == 0) {
        printf("No books in inventory.\n");
        return;
    }

    int ids[MAX_BOOKS];
    int quantities[MAX_BOOKS];
    int itemCount = 0;
    double total = 0.0;

    displayBooks();
    printf("\nEnter book ID and quantity. Enter ID 0 to finish.\n");

    while (itemCount < MAX_BOOKS) {
        int id = readInt("Book ID (0 to finish): ", 0, 1000000);
        if (id == 0) {
            break;
        }

        int index = findBookById(id);
        if (index < 0) {
            printf("  No book with ID %d.\n", id);
            continue;
        }
        if (inventory[index].stock == 0) {
            printf("  \"%s\" is out of stock.\n", inventory[index].title);
            continue;
        }

        int quantity = readInt("Quantity: ", 1, 100000);
        if (!updateStock(index, quantity)) {
            printf("  Only %d copies of \"%s\" in stock.\n",
                   inventory[index].stock, inventory[index].title);
            continue;
        }

        ids[itemCount] = index;
        quantities[itemCount] = quantity;
        itemCount++;
        total += inventory[index].price * quantity;
        printf("  Added %d x %s\n", quantity, inventory[index].title);
    }

    if (itemCount == 0) {
        printf("No items sold. Bill cancelled.\n");
        return;
    }

    /* Print the bill on screen and save a copy in a file. */
    FILE *outputs[2] = {stdout, fopen(BILL_FILE, "w")};
    for (int outputIndex = 0; outputIndex < 2; outputIndex++) {
        FILE *fp = outputs[outputIndex];
        if (fp == NULL) {
            continue;
        }

        fprintf(fp, "\n=================== BOOKSHOP BILL ===================\n");
        fprintf(fp, "%-4s %-28s %5s %9s %10s\n",
                "No", "Title", "Qty", "Price", "Amount");
        fprintf(fp, "-----------------------------------------------------\n");
        for (int i = 0; i < itemCount; i++) {
            Book *book = &inventory[ids[i]];
            fprintf(fp, "%-4d %-28.28s %5d %9.2f %10.2f\n",
                    i + 1,
                    book->title,
                    quantities[i],
                    book->price,
                    book->price * quantities[i]);
        }
        fprintf(fp, "-----------------------------------------------------\n");
        fprintf(fp, "%-49s %10.2f\n", "TOTAL", total);
        fprintf(fp, "=====================================================\n");
    }

    if (outputs[1] != NULL) {
        fclose(outputs[1]);
        printf("Bill saved to %s\n", BILL_FILE);
    }
    if (saveInventory()) {
        printf("Stock updated and inventory saved.\n");
    }
}

void showMenu(void) {
    printf("\n====== BOOKSHOP MANAGEMENT SYSTEM ======\n");
    printf(" 1. Add new book\n");
    printf(" 2. Display available books\n");
    printf(" 3. Generate sales bill\n");
    printf(" 4. Save inventory to file\n");
    printf(" 5. Load inventory from file\n");
    printf(" 6. Exit\n");
}

int main(void) {
    if (loadInventory()) {
        printf("Loaded %d book(s) from %s.\n", bookCount, DATA_FILE);
    } else {
        printf("No saved inventory found. Starting empty.\n");
    }

    int choice;
    do {
        showMenu();
        choice = readInt("Enter your choice (1-6): ", 1, 6);

        switch (choice) {
            case 1:
                addBook();
                break;
            case 2:
                displayBooks();
                break;
            case 3:
                generateBill();
                break;
            case 4:
                if (saveInventory()) {
                    printf("Inventory saved to %s.\n", DATA_FILE);
                }
                break;
            case 5:
                if (loadInventory()) {
                    printf("Loaded %d book(s).\n", bookCount);
                } else {
                    printf("Could not load %s.\n", DATA_FILE);
                }
                break;
            case 6:
                saveInventory();
                printf("Inventory saved. Goodbye!\n");
                break;
        }
    } while (choice != 6);

    return 0;
}
