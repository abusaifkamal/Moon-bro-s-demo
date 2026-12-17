# Bookshop Management System

A console-based bookshop application written in C. It manages a small book inventory, processes sales, prints bills, and saves inventory data between runs.

## Features

- Add books with title, author, price, and stock quantity
- Display books currently in inventory
- Create a bill for a sale and reduce stock
- Save inventory in `inventory.dat` and load it on the next run
- Save the latest bill in `last_bill.txt`
- Validate menu choices, prices, quantities, and book IDs

## Build and run

Use a C compiler with C99 support:

```sh
gcc -std=c99 bookshop_management_system.c -o bookshop
./bookshop
```

The program creates its data files in the directory from which it is run.

## Source

See [bookshop_management_system.c](bookshop_management_system.c).
