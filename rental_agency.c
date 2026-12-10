#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX_WORD        30

#define MAX_PLATE       10

#define CARD_DIGITS     16

#define START_CAPACITY  4

#define MIN_YEAR        1990

#define CURRENT_YEAR    2026

#define MIN_PRICE       10.0f

#define MAX_PRICE       1000.0f

#define MAX_RENTAL_DAYS 30

#define LATE_FEE_FACTOR 1.5f

#define VEHICLES_FILE "vehicles.txt"

#define CUSTOMERS_FILE "customers.txt"

#define RENTALS_FILE "rentals.txt"

#define OK                   0
#define ERR_NOT_FOUND       -1
#define ERR_INVALID         -2
#define ERR_UNAVAILABLE     -3
#define ERR_MEMORY          -4
#define ERR_FILE            -5

typedef struct {
    int day;
    int month;
    int year;
} Date;

typedef struct {
    int id;
    char brand[MAX_WORD];
    char model[MAX_WORD];
    char plate[MAX_PLATE];
    char category;

    int year;
    float price_per_day;
    bool available;
} Vehicle;

typedef struct {
    int id;
    char first_name[MAX_WORD];
    char last_name[MAX_WORD];
} Customer;

typedef union {
    char card_number[CARD_DIGITS + 1];
    float cash_given;
} PaymentDetails;

typedef struct {
    char method;
    PaymentDetails details;
} Payment;


typedef struct Rental {
    int id;
    int vehicle_id;
    int customer_id;
    Date start;
    int days;
    bool insurance;
    float total_cost;
    Payment payment;
    bool active;
    struct Rental *next;
}

Rental;

int show_customer_menu(void);

int show_main_menu(const Vehicle *fleet, int count);

int show_vehicle_menu(void);

Customer *add_customer(Customer *list, int *count);

void print_customer(const Customer *c);

Customer *find_customer_by_id(Customer *list, int count, int id);

int process_payment(Payment *p, float amount_due);
Rental *add_rental(Rental *head, Rental data);
bool rent_valid_date(Date date);
int rent_next_rental_id(const Rental *head);
int rent_read_yes_no(const char *prompt, char *answer);
bool rent_read_line(const char *prompt, char *line, int size);

// MAIN METHOD ===============================
int main(void) {
    Vehicle *fleet = NULL;
    int vehicle_count = 0;
    Customer *customers = malloc(START_CAPACITY * sizeof(Customer));
    if (customers == NULL) {
        printf("Allocation failed!");
        return 1;
    }
    int customer_count = 0;
    int choice;
    int customer_choice;
    do {
        choice = show_main_menu(fleet, vehicle_count);
        switch (choice) {
            case 1:
                printf("Vehicle management selected\n");
                break;

            case 2:
                do {
                    customer_choice = show_customer_menu();
                    switch (customer_choice) {
                        case 1: {
                            Customer *updated_list = add_customer(customers, &customer_count);
                            if (updated_list == NULL) {
                                printf("Allocation Failed!");
                            } else {
                                customers = updated_list;
                            }
                            break;
                        }
                        case 2:
                            if (customer_count == 0) {
                            printf("No customers registered\n");
                            break;
                            }
                            printf("%4s  %-29s  %-29s\n", "ID", "First name", "Last name");
                            for (int i=0; i<customer_count; i++) {
                                print_customer(&customers[i]);
                            }
                            break;
                        case 3: {
                            char line[80];
                            int id;
                            char extra;

                            printf("Customer ID: ");
                            fflush(stdout);

                            if (fgets(line, sizeof(line), stdin) == NULL) {
                                break;
                            }

                            if (sscanf(line, "%5d %c", &id, &extra) != 1 ||
                                id < 1 || id > 10000) {
                                printf("Enter a customer ID from 1 to 10000.\n");
                                break;
                                }

                            Customer *customer = find_customer_by_id(customers, customer_count, id);

                            if (customer == NULL) {
                                printf("Customer not found.\n");
                            } else {
                                print_customer(customer);
                            }

                            break;
                        }

                        case 0:
                            break;
                        default: printf("Invalid Customer Option");
                    }
                } while (customer_choice != 0);
                break;

            case 3:
                printf("Rentals & returns selected\n");
                break;

            case 4:
                printf("Save data selected\n");
                break;

            case 5:
                printf("Load data selected\n");
                break;

            case 0:
                break;

            default:
                printf("Invalid option.\n");
                break;
        }
    } while (choice != 0);
    free(customers);
    return 0;
}

// MAIN METHOD END ====================
void print_customer(const Customer *c) {
    printf("%4d %-29s %-29s\n", c->id, c->first_name, c->last_name);
}

Customer *find_customer_by_id(Customer *list, int count, int id) {
    for (int i=0; i<count; i++) {
        if (list[i].id == id) {
            return &list[i];
        }
    }
    return NULL;
}

Customer *add_customer(Customer *list, int *count) {
    Customer new_customer = {0};
    char line[80];
    char extra;
    printf("First name: ");
    fflush(stdout);
    if (fgets(line, sizeof(line), stdin) == NULL ||
        sscanf(line, "%29s %c", new_customer.first_name, &extra) != 1) {
        printf("Enter one first name of up to 29 characters.\n");
        return list;
    }

    printf("Last name: ");
    fflush(stdout);

    if (fgets(line, sizeof(line), stdin) == NULL ||
        sscanf(line, "%29s %c", new_customer.last_name, &extra) != 1) {
        printf("Enter one last name of up to 29 characters.\n");
        return list;
    }

    int largest_id = 0;
    for (int i = 0; i < *count; i++) {
        if (list[i].id > largest_id) {
            largest_id = list[i].id;
        }
    }

    new_customer.id = largest_id + 1;
    int capacity = START_CAPACITY;

    while (capacity < *count) {
        capacity *= 2;
    }
    if (*count == capacity) {
        Customer *larger_list = realloc(list, 2 * capacity * sizeof(Customer));
        if (larger_list == NULL) {
            return NULL;
        }
        list = larger_list;
    }
    list[*count] = new_customer;
    (*count)++;

    printf("Customer registered with ID %d.\n", new_customer.id);
    return list;
}


int show_customer_menu(void) {
    printf("\n--- CUSTOMER MANAGEMENT ---\n"
        "1. Register a customer\n"
        "2. List all customers\n"
        "3. Find customer by ID\n"
        "0. Back to main menu\n");

    char line[80];
    int choice;
    char extra;

    while (true) {
        printf("Customer menu choice: ");
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL) {
            return 0;
        }

        if (sscanf(line, "%d %c", &choice, &extra) == 1 &&
            choice >= 0 && choice <= 3) {
            return choice;
        }

        printf("Enter a number from 0 to 3.\n");
    }
}

int show_main_menu(const Vehicle *fleet, int count) {
    int available = 0;
    for (int i = 0; i < count; i++) {
        if (fleet[i].available == true) {
            available++;
        }
    }


    printf("Rental Agency DEBUG \n");
    printf("%d | %d | %d\n", count, available, count - available);
    printf("1. Vehicle Management\n"
        "2. Customer Management\n"
        "3. Rentals & Returns\n"
        "4. Save data\n"
        "5. Load data\n"
        "0. Exit\n"
    );
    char line[80];
    int choice;
    char extra;

    while (true) {
        printf("Your choice: ");
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL) {
            return 0;
        }

        if (sscanf(line, "%d", &choice, &extra) == 1 &&
            choice >= 0 && choice <= 5) {
            return choice;
        }

        printf("Enter a number from 0 to 5.\n");
    }
}
int process_payment(Payment *p, float amount_due) {
    char line[80];
    char method;
    char extra;

    if (p == NULL || !(amount_due >= 0.0f)) {
        return ERR_INVALID;
    }

    while (true) {
        if (!rent_read_line("Payment method (C = card, H = cash): ", line, sizeof(line))) {
            return ERR_INVALID;
        }
        if (sscanf(line, " %c %c", &method, &extra) == 1 &&
            (method == 'C' || method == 'c' || method == 'H' || method == 'h')) {
            break;
        }
        printf("Enter C for card or H for cash.\n");
    }

    if (method == 'C' || method == 'c') {
        char card[CARD_DIGITS + 1];

        while (true) {
            if (!rent_read_line("Card number (exactly 16 digits): ", line, sizeof(line))) {
                return ERR_INVALID;
            }
            if (sscanf(line, "%16s %c", card, &extra) == 1 &&
                strlen(card) == CARD_DIGITS) {
                bool digits_only = true;
                for (int i = 0; i < CARD_DIGITS; i++) {
                    if (card[i] < '0' || card[i] > '9') {
                        digits_only = false;
                        break;
                    }
                }
                if (digits_only) {
                    p->method = 'C';
                    strcpy(p->details.card_number, card);
                    return OK;
                }
            }
            printf("Enter exactly 16 digits.\n");
        }
    }

    while (true) {

        char amount[38];
        float cash;
        if (!rent_read_line("Cash given (EUR): ", line, sizeof(line))) {
            return ERR_INVALID;
        }
        if (sscanf(line, "%37s %c", amount, &extra) == 1) {
            bool decimal = true;
            for (int i = 0; amount[i] != '\0'; i++) {
                if ((amount[i] < '0' || amount[i] > '9') && amount[i] != '.') {
                    decimal = false;
                    break;
                }
            }
            if (decimal && sscanf(amount, "%f%c", &cash, &extra) == 1) {
                if (cash >= amount_due) {
                    p->method = 'H';
                    p->details.cash_given = cash;
                    printf("Change: %.2f EUR\n", cash - amount_due);
                    return OK;
                }
                printf("Enter at least %.2f EUR.\n", amount_due);
                continue;
            }
        }
        printf("Enter a valid cash amount in EUR.\n");
    }
}


Rental *add_rental(Rental *head, Rental data) {
    Rental *node = malloc(sizeof(Rental));
    if (node == NULL) {
        return NULL;
    }

    *node = data;
    node->next = head;
    return node;
}


bool rent_valid_date(Date date) {
    int days_in_month;
    bool leap_year;

    if (date.year < 1 || date.month < 1 || date.month > 12) {
        return false;
    }

    leap_year = date.year % 400 == 0 ||
                (date.year % 4 == 0 && date.year % 100 != 0);

    switch (date.month) {
        case 2:
            days_in_month = 28;
            if (leap_year) {
                days_in_month = 29;
            }
            break;
        case 4:
        case 6:
        case 9:
        case 11:
            days_in_month = 30;
            break;
        default:
            days_in_month = 31;
            break;
    }

    return date.day >= 1 && date.day <= days_in_month;
}


int rent_next_rental_id(const Rental *head) {
    int largest_id = 0;

    for (const Rental *current = head; current != NULL; current = current->next) {
        if (current->id > largest_id) {
            largest_id = current->id;
        }
    }

    return largest_id + 1;
}


int rent_read_yes_no(const char *prompt, char *answer) {
    char line[80];
    char choice;
    char extra;

    while (true) {
        if (!rent_read_line(prompt, line, sizeof(line))) {
            return 0;
        }
        if (sscanf(line, " %c %c", &choice, &extra) == 1 &&
            (choice == 'y' || choice == 'Y' || choice == 'n' || choice == 'N')) {
            *answer = choice;
            return 1;
        }
        printf("Please answer y or n.\n");
    }
}


bool rent_read_line(const char *prompt, char *line, int size) {
    printf("%s", prompt);
    fflush(stdout);

    if (fgets(line, size, stdin) == NULL) {
        return false;
    }

    if ((int)strlen(line) == size - 1 && line[size - 2] != '\n') {
        while (fgets(line, size, stdin) != NULL) {
            int length = (int)strlen(line);
            if (length > 0 && line[length - 1] == '\n') {
                break;
            }
        }
        line[0] = '\0';
    }

    return true;
}
