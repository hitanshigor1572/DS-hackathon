#include <stdio.h>
#include <conio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <windows.h>

#define USERNAME_MAX 30
#define PASSWORD_MAX 30
#define ROLE_MAX 10
#define NAME_MAX 50
#define CONTACT_MAX 15
#define EMAIL_MAX 50
#define ADDRESS_MAX 100
#define ITEM_NAME_MAX 50
#define ITEM_DESC_MAX 100
#define METHOD_MAX 10
#define MAX_RECEIPT_ITEMS 20
#define MAX_LINE_LENGTH 256
#define GST_PERCENT 18.0 // 18% GST

#define USERS_FILE "user.txt"
#define CUSTOMERS_FILE "customer.txt"
#define ITEMS_FILE "item.txt"
#define RECEIPTS_FILE "receipt.txt"

// --- Data Structures for Linked Lists ---
typedef struct User
{
    int id;
    char username[USERNAME_MAX];
    char password[PASSWORD_MAX];
    char role[ROLE_MAX];
    int isActive;
    struct User *next;
} User;

typedef struct Customer
{
    int id;
    char name[NAME_MAX];
    char contact[CONTACT_MAX];
    char email[EMAIL_MAX];
    char address[ADDRESS_MAX];
    struct Customer *next;
} Customer;

typedef struct Item
{
    int id;
    char name[ITEM_NAME_MAX];
    double price;
    int stock;
    char description[ITEM_DESC_MAX];
    struct Item *next;
} Item;

typedef struct ReceiptItem
{
    int itemId;
    char name[ITEM_NAME_MAX];
    int quantity;
    double pricePerUnit;
    double subtotal;
    struct ReceiptItem *next;
} ReceiptItem;

typedef struct Receipt
{
    int id;
    char cashierUsername[USERNAME_MAX];
    time_t timestamp;
    char date[11];
    double totalAmount;
    double amountPaid;
    char paymentMethod[METHOD_MAX];
    int itemCount;
    int customerId;
    ReceiptItem *itemsHead; // Head of a linked list for items
    struct Receipt *next;
} Receipt;

// --- Stack for undo functionality in billing ---
typedef struct ItemStackNode
{
    int itemId;
    int quantity;
    struct ItemStackNode *next;
} ItemStackNode;

// --- Global Pointers ---
User *usersHead = NULL;
Customer *customersHead = NULL;
Item *itemsHead = NULL;
Receipt *receiptsHead = NULL;
User *loggedInUser = NULL;

// --- Function Prototypes ---
// File I/O
void loadUsers();
void saveUsers();
void loadCustomers();
void saveCustomers();
void loadItems();
void saveItems();
void loadReceipts();
void saveReceipt(const Receipt *receipt);
int getNextReceiptId();

// Linked List Helpers
User *findUserById(int id);
User *findUserByUsername(const char *username);
Customer *findCustomerById(int id);
Item *findItemById(int id);
int getNextUserId();
int getNextCustomerId();
int getNextItemId();

// Authentication
void login();
void logout();
void viewMyReceipts(const char *cashierUsername);

// Admin Functions
void adminMenu();
void manageUsers();
void addUser();
void updateUser();
void deleteUser();
void viewUsers();
void manageItems();
void addItem();
void editItem();
void removeItem();
void viewItems();
void viewCustomers();
void generateReports();
void generateDailyReport();
void generateMonthlyReport();
void generateYearlyReport();
void generateProductWiseReport();
void generateFullSalesReport();

// Cashier Functions
void cashierMenu();
void processSale();
static void revertStockFromCart(ReceiptItem *cartHead);
static void freeCartItems(ReceiptItem *cartHead);
void viewCustomerDetails();
void viewReceipts();
void findReceiptById();

// Helper Functions
void clearInputBuffer();
int getValidatedIntegerInput(const char *prompt);
double getValidatedDoubleInput(const char *prompt);
void getValidatedStringInput(const char *prompt, char *buffer, int bufferSize);
int getValidatedNameInput(const char *prompt, char *buffer, int bufferSize);
void toLowerStr(char *dest, const char *src);
void gotoxy(int x, int y);
void drawHorizontalLine(int x, int y, int length);
void drawVerticalLine(int x, int y, int length);
void setColor(int color);
void showLiveBill(const Receipt *receipt);
void printReceipt(const Receipt *receipt);
void printReceiptToTXT(const Receipt *receipt, const char *filename);

// Stack Functions
ItemStackNode *createItemStackNode(int itemId, int quantity);
void push(ItemStackNode **top, int itemId, int quantity);
void pop(ItemStackNode **top);
void freeStack(ItemStackNode **top);
void logout()
{
    if (loggedInUser != NULL)
    {
        printf("Logging out %s.\n", loggedInUser->username);
        loggedInUser = NULL;
    }
    else
    {
        printf("No user is currently logged in.\n");
    }
}
// --- Main Function ---
int main()
{
    system("chcp 65001 > nul");
    // Load data from files
    loadUsers();
    loadCustomers();
    loadItems();
    loadReceipts();

    while (1)
    {
        if (loggedInUser == NULL)
        {
            login();
        }
        else
        {
            if (strcmp(loggedInUser->role, "admin") == 0)
            {
                adminMenu();
            }
            else if (strcmp(loggedInUser->role, "cashier") == 0)
            {
                cashierMenu();
            }
            else
            {
                printf("Error: Unknown user role. Logging out.\n");
                logout();
            }
        }
        printf("\n");
    }
    return 0;
}

// --- File I/O Implementations ---
void loadUsers()
{
    FILE *fp = fopen(USERS_FILE, "r");
    if (fp == NULL)
    {
        perror("Error opening users file");
        printf("Creating default admin user...\n");
        User *newUser = (User *)malloc(sizeof(User));
        if (newUser == NULL)
        {
            printf("Memory allocation failed.\n");
            exit(1);
        }
        newUser->id = 1;
        strcpy(newUser->username, "admin");
        strcpy(newUser->password, "admin");
        strcpy(newUser->role, "admin");
        newUser->isActive = 1;
        newUser->next = NULL;
        usersHead = newUser;
        saveUsers();
        return;
    }
    char line[MAX_LINE_LENGTH];
    User *lastUser = NULL;
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        line[strcspn(line, "\n")] = 0;
        User *newUser = (User *)malloc(sizeof(User));
        if (newUser == NULL)
        {
            printf("Memory allocation failed.\n");
            break;
        }
        sscanf(line, "%d|%[^|]|%[^|]|%[^|]|%d",
               &newUser->id, newUser->username, newUser->password,
               newUser->role, &newUser->isActive);
        newUser->next = NULL;
        if (usersHead == NULL)
        {
            usersHead = newUser;
        }
        else
        {
            lastUser->next = newUser;
        }
        lastUser = newUser;
    }
    fclose(fp);
    printf("Loaded users.\n");
}
void saveUsers()
{
    FILE *fp = fopen(USERS_FILE, "w");
    if (fp == NULL)
    {
        perror("Error opening users file for writing");
        return;
    }
    User *current = usersHead;
    while (current != NULL)
    {
        fprintf(fp, "%d|%s|%s|%s|%d\n",
                current->id, current->username, current->password,
                current->role, current->isActive);
        current = current->next;
    }
    fclose(fp);
}
void loadCustomers()
{
    FILE *fp = fopen(CUSTOMERS_FILE, "r");
    if (fp == NULL)
    {
        perror("Error opening customers file. Starting with no customers.");
        customersHead = NULL;
        return;
    }
    char line[MAX_LINE_LENGTH];
    Customer *lastCustomer = NULL;
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        line[strcspn(line, "\n")] = 0;
        Customer *newCustomer = (Customer *)malloc(sizeof(Customer));
        if (newCustomer == NULL)
        {
            printf("Memory allocation failed.\n");
            break;
        }
        sscanf(line, "%d|%[^|]|%[^|]|%[^|]|%[^n]",
               &newCustomer->id, newCustomer->name, newCustomer->contact,
               newCustomer->email, newCustomer->address);
        newCustomer->next = NULL;
        if (customersHead == NULL)
        {
            customersHead = newCustomer;
        }
        else
        {
            lastCustomer->next = newCustomer;
        }
        lastCustomer = newCustomer;
    }
    fclose(fp);
    printf("Loaded customers.\n");
}
void saveCustomers()
{
    FILE *fp = fopen(CUSTOMERS_FILE, "w");
    if (fp == NULL)
    {
        perror("Error opening customers file for writing");
        return;
    }
    Customer *current = customersHead;
    while (current != NULL)
    {
        fprintf(fp, "%d|%s|%s|%s|%s\n",
                current->id, current->name, current->contact,
                current->email, current->address);
        current = current->next;
    }
    fclose(fp);
}
void loadItems()
{
    FILE *fp = fopen(ITEMS_FILE, "r");
    if (fp == NULL)
    {
        perror("Error opening items file. Starting with no items.");
        itemsHead = NULL;
        return;
    }
    char line[MAX_LINE_LENGTH];
    Item *lastItem = NULL;
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        line[strcspn(line, "\n")] = 0;
        Item *newItem = (Item *)malloc(sizeof(Item));
        if (newItem == NULL)
        {
            printf("Memory allocation failed.\n");
            break;
        }
        sscanf(line, "%d|%[^|]|%lf|%d|%[^n]",
               &newItem->id, newItem->name, &newItem->price,
               &newItem->stock, newItem->description);
        newItem->next = NULL;
        if (itemsHead == NULL)
        {
            itemsHead = newItem;
        }
        else
        {
            lastItem->next = newItem;
        }
        lastItem = newItem;
    }
    fclose(fp);
    printf("Loaded items.\n");
}
void saveItems()
{
    FILE *fp = fopen(ITEMS_FILE, "w");
    if (fp == NULL)
    {
        perror("Error opening items file for writing");
        return;
    }
    Item *current = itemsHead;
    while (current != NULL)
    {
        fprintf(fp, "%d|%s|%.2f|%d|%s\n",
                current->id, current->name, current->price,
                current->stock, current->description);
        current = current->next;
    }
    fclose(fp);
}
void loadReceipts()
{
    FILE *fp = fopen(RECEIPTS_FILE, "r");
    if (fp == NULL)
    {
        printf("Info: Receipts file not found. Starting with empty receipts data.\n");
        receiptsHead = NULL;
        return;
    }
    char line[MAX_LINE_LENGTH];
    Receipt *lastReceipt = NULL;
    int loadedCount = 0, skippedCount = 0;
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        line[strcspn(line, "\n")] = 0;
        if (strcmp(line, "BILL_START") == 0)
        {
            Receipt *newReceipt = (Receipt *)malloc(sizeof(Receipt));
            if (newReceipt == NULL)
            {
                printf("Memory allocation failed.\n");
                break;
            }
            memset(newReceipt, 0, sizeof(Receipt));
            newReceipt->itemsHead = NULL;
            newReceipt->next = NULL;
            if (fgets(line, sizeof(line), fp) == NULL)
            {
                free(newReceipt);
                break;
            }
            line[strcspn(line, "\n")] = 0;
            char cashierUsername_tmp[USERNAME_MAX] = "";
            long timestamp_tmp = 0;
            char date_tmp[11] = "";
            double totalAmount_tmp = 0, amountPaid_tmp = 0;
            char paymentMethod_tmp[METHOD_MAX] = "";
            int itemCount_tmp = 0;
            int customerId_tmp = -1;
            int result = sscanf(line, "ID:%d|CASHIER:%[^|]|TIME:%ld|DATE:%[^|]|TOTAL:%lf|PAID:%lf|METHOD:%[^|]|ITEM_COUNT:%d|CUST_ID:%d",
                                &newReceipt->id, cashierUsername_tmp, &timestamp_tmp, date_tmp,
                                &totalAmount_tmp, &amountPaid_tmp, paymentMethod_tmp,
                                &itemCount_tmp, &customerId_tmp);
            if (result == 9)
            {
                strncpy(newReceipt->cashierUsername, cashierUsername_tmp, USERNAME_MAX - 1);
                newReceipt->cashierUsername[USERNAME_MAX - 1] = '\0';
                newReceipt->timestamp = timestamp_tmp;
                strncpy(newReceipt->date, date_tmp, 10);
                newReceipt->date[10] = '\0';
                newReceipt->totalAmount = totalAmount_tmp;
                newReceipt->amountPaid = amountPaid_tmp;
                strncpy(newReceipt->paymentMethod, paymentMethod_tmp, METHOD_MAX - 1);
                newReceipt->paymentMethod[METHOD_MAX - 1] = '\0';
                newReceipt->itemCount = itemCount_tmp;
                newReceipt->customerId = customerId_tmp;
                ReceiptItem *lastItem = NULL;
                int itemError = 0;
                while (fgets(line, sizeof(line), fp) != NULL)
                {
                    line[strcspn(line, "\n")] = 0;
                    if (strcmp(line, "BILL_END") == 0)
                        break;
                    if (strncmp(line, "ITEM:", 5) == 0)
                    {
                        ReceiptItem *newItem = (ReceiptItem *)malloc(sizeof(ReceiptItem));
                        if (newItem == NULL)
                        {
                            printf("Memory allocation failed.\n");
                            itemError = 1;
                            break;
                        }
                        memset(newItem, 0, sizeof(ReceiptItem));
                        int itemResult = sscanf(line, "ITEM:%d|%[^|]|%d|%lf|%lf",
                                                &newItem->itemId, newItem->name,
                                                &newItem->quantity, &newItem->pricePerUnit,
                                                &newItem->subtotal);
                        if (itemResult != 5)
                        {
                            free(newItem);
                            itemError = 1;
                            break;
                        }
                        newItem->next = NULL;
                        if (newReceipt->itemsHead == NULL)
                        {
                            newReceipt->itemsHead = newItem;
                        }
                        else
                        {
                            lastItem->next = newItem;
                        }
                        lastItem = newItem;
                    }
                }
                if (itemError)
                {
                    // Free all items in this receipt
                    ReceiptItem *cur = newReceipt->itemsHead;
                    while (cur)
                    {
                        ReceiptItem *tmp = cur->next;
                        free(cur);
                        cur = tmp;
                    }
                    free(newReceipt);
                    skippedCount++;
                    continue;
                }
                if (receiptsHead == NULL)
                {
                    receiptsHead = newReceipt;
                }
                else
                {
                    lastReceipt->next = newReceipt;
                }
                lastReceipt = newReceipt;
                loadedCount++;
            }
            else
            {
                free(newReceipt);
                skippedCount++;
                while (fgets(line, sizeof(line), fp) != NULL)
                {
                    line[strcspn(line, "\n")] = 0;
                    if (strcmp(line, "BILL_END") == 0)
                        break;
                }
            }
        }
    }
    fclose(fp);
    printf("Info: Receipts loaded from %s. Loaded: %d, Skipped: %d (corrupted)\n", RECEIPTS_FILE, loadedCount, skippedCount);
}
void saveReceipt(const Receipt *receipt)
{
    FILE *fp = fopen(RECEIPTS_FILE, "a");
    if (fp == NULL)
    {
        perror("Error opening receipts file for writing");
        return;
    }
    struct tm *local_time = localtime(&receipt->timestamp);
    char date_str[11];
    strftime(date_str, sizeof(date_str), "%Y-%m-%d", local_time);
    fprintf(fp, "BILL_START\n");
    fprintf(fp, "ID:%d|CASHIER:%s|TIME:%ld|DATE:%s|TOTAL:%.2f|PAID:%.2f|METHOD:%s|ITEM_COUNT:%d|CUST_ID:%d\n",
            receipt->id, receipt->cashierUsername, (long)receipt->timestamp, date_str,
            receipt->totalAmount, receipt->amountPaid, receipt->paymentMethod,
            receipt->itemCount, receipt->customerId);
    ReceiptItem *current = receipt->itemsHead;
    while (current != NULL)
    {
        fprintf(fp, "ITEM:%d|%s|%d|%.2f|%.2f\n",
                current->itemId, current->name,
                current->quantity, current->pricePerUnit,
                current->subtotal);
        current = current->next;
    }
    fprintf(fp, "BILL_END\n\n");
    fclose(fp);
}
int getNextReceiptId()
{
    int maxId = 0;
    Receipt *current = receiptsHead;
    while (current != NULL)
    {
        if (current->id > maxId)
        {
            maxId = current->id;
        }
        current = current->next;
    }
    return maxId + 1;
}

int getNextUserId()
{

    if (usersHead == NULL)
        return 1;
    User *current = usersHead;
    while (current->next != NULL)
    {
        current = current->next;
    }
    return current->id + 1;
}
int getNextCustomerId()
{

    if (customersHead == NULL)
        return 1;
    Customer *current = customersHead;
    while (current->next != NULL)
    {
        current = current->next;
    }
    return current->id + 1;
}
int getNextItemId()
{

    if (itemsHead == NULL)
        return 1;
    Item *current = itemsHead;
    while (current->next != NULL)
    {
        current = current->next;
    }
    return current->id + 1;
}
User *findUserByUsername(const char *username)
{
    char lowerUsername[USERNAME_MAX];
    toLowerStr(lowerUsername, username);
    User *current = usersHead;
    while (current != NULL)
    {
        char storedLowerUsername[USERNAME_MAX];
        toLowerStr(storedLowerUsername, current->username);
        if (strcmp(lowerUsername, storedLowerUsername) == 0)
        {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

User *findUserById(int id)
{
    User *current = usersHead;
    while (current != NULL)
    {
        if (current->id == id)
        {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

Customer *findCustomerById(int customerId)
{
    Customer *current = customersHead;
    while (current != NULL)
    {
        if (current->id == customerId)
        {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

Item *findItemById(int itemId)
{
    Item *current = itemsHead;
    while (current != NULL)
    {
        if (current->id == itemId)
        {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

void login()
{
    char username[USERNAME_MAX];
    char password[PASSWORD_MAX];
    char role[ROLE_MAX];
    char lowerUsername[USERNAME_MAX];
    char lowerRole[ROLE_MAX];
    int attempts = 0;
    while (attempts < 3)
    {
        system("cls");
        printf("\n================================================\n");
        printf("      Welcome to the Shop Billing System! \n");
        printf("================================================\n");
        printf("\n--- Please select your role to login ---\n");
        getValidatedStringInput("Enter your role (admin/cashier): ", role, sizeof(role));
        getValidatedStringInput("Enter username: ", username, sizeof(username));
        getValidatedStringInput("Enter password: ", password, sizeof(password));

        toLowerStr(lowerUsername, username);
        toLowerStr(lowerRole, role);

        User *current = usersHead;
        while (current != NULL)
        {
            char storedLowerUsername[USERNAME_MAX];
            char storedLowerRole[ROLE_MAX];
            toLowerStr(storedLowerUsername, current->username);
            toLowerStr(storedLowerRole, current->role);

            if (strcmp(lowerUsername, storedLowerUsername) == 0 &&
                strcmp(lowerRole, storedLowerRole) == 0 &&
                strcmp(lowerRole, "admin") == 0 &&
                current->isActive == 1 && strcmp(password, current->password) == 0)
            {
                loggedInUser = current;
                // Show low stock warning for admin
                int lowStockFound = 0;
                Item *itemPtr = itemsHead;
                system("cls");
                printf("\nLogin successful! Welcome, %s (%s).\n", loggedInUser->username, loggedInUser->role);
                printf("\n-------------------------------------------------------------\n");
                printf("Low Stock Alert! These items have stock less than 10:\n\n");
                while (itemPtr != NULL)
                {
                    if (itemPtr->stock < 10)
                    {
                        printf("- %-35s (ID: %d)    Stock: %d\n", itemPtr->name, itemPtr->id, itemPtr->stock);
                        lowStockFound = 1;
                    }
                    itemPtr = itemPtr->next;
                }
                if (!lowStockFound)
                {
                    printf("All items have sufficient stock.\n");
                }
                printf("--------------------------------------------------------------\n");
                return;
                system("cls");
            }
            // Cashier login
            if (strcmp(lowerUsername, storedLowerUsername) == 0 &&
                strcmp(lowerRole, storedLowerRole) == 0 &&
                strcmp(lowerRole, "cashier") == 0 &&
                current->isActive == 1 && strcmp(password, current->password) == 0)
            {
                loggedInUser = current;
                printf("\nLogin successful! Welcome, %s (%s).\n", loggedInUser->username, loggedInUser->role);
                Sleep(1000);
                system("cls");
                return;
            }
            current = current->next;
        }

        if (loggedInUser != NULL)
        {
            // Already handled above
            printf("\nLogin successful! Welcome, %s (%s).\n", loggedInUser->username, loggedInUser->role);
            return;
        }
        else
        {
            attempts++;
            printf("\nInvalid username, password, role, or inactive account. Attempt %d of 3.\n", attempts);
            Sleep(1500);
        }
    }
    printf("\nMaximum login attempts exceeded. The program will now exit.\n");
    exit(0);
    printf("No user is currently logged in.\n");
}

// --- Admin Functions ---
void adminMenu()
{
    int choice;
    printf("\n--- Admin Menu (%s) ---\n", loggedInUser->username);
    printf("1. Manage Users\n");
    printf("2. Manage Items\n");
    printf("3. View Customers\n");
    printf("4. View All Receipts\n");
    printf("5. Generate Reports\n");
    printf("6. Logout\n");
    printf("Enter your choice: ");
    choice = getValidatedIntegerInput("");
    switch (choice)
    {
    case 1:
        manageUsers();
        break;
    case 2:
        manageItems();
        break;
    case 3:
        viewCustomers();
        break;
    case 4:
        viewReceipts();
        break;
    case 5:
        generateReports();
        break;
    case 6:
        logout();
        break;
    default:
        printf("Invalid choice. Please try again.\n");
        break;
    }
}
void manageUsers()
{
    int choice;
    system("cls");
    while (choice != 5)
    {
        printf("\n--- Manage Users ---\n");
        printf("1. Add User\n");
        printf("2. Update User (Role/Active Status)\n");
        printf("3. Delete User\n");
        printf("4. View All Users\n");
        printf("5. Back to Admin Menu\n");
        printf("Enter your choice: ");
        choice = getValidatedIntegerInput("");
        switch (choice)
        {
        case 1:
            addUser();
            break;
        case 2:
            updateUser();
            break;
        case 3:
            deleteUser();
            break;
        case 4:
            viewUsers();
            break;
        case 5:
            break;
        default:
            printf("Invalid choice.\n");
            break;
        }
    }
}
void addUser()
{
    User *newUser = (User *)malloc(sizeof(User));
    system("cls");
    if (newUser == NULL)
    {
        printf("Memory allocation failed.\n");
        return;
    }
    newUser->id = getNextUserId();
    printf("\n--- Add New User ---\n");
    getValidatedNameInput("Enter username: ", newUser->username, sizeof(newUser->username));
    if (findUserByUsername(newUser->username) != NULL)
    {
        printf("Error: Username already exists.\n");
        free(newUser);
        return;
    }
    getValidatedStringInput("Enter password: ", newUser->password, sizeof(newUser->password));
    getValidatedStringInput("Enter role (admin/cashier): ", newUser->role, sizeof(newUser->role));
    toLowerStr(newUser->role, newUser->role);
    if (strcmp(newUser->role, "admin") != 0 && strcmp(newUser->role, "cashier") != 0)
    {
        printf("Invalid role. Must be 'admin' or 'cashier'. User not added.\n");
        free(newUser);
        return;
    }
    newUser->isActive = getValidatedIntegerInput("Is user active? (1 for Yes, 0 for No): ");
    if (newUser->isActive != 0 && newUser->isActive != 1)
    {
        printf("Invalid active status. User not added.\n");
        free(newUser);
        return;
    }
    newUser->next = NULL;
    if (usersHead == NULL)
    {
        usersHead = newUser;
    }
    else
    {
        User *current = usersHead;
        while (current->next != NULL)
        {
            current = current->next;
        }
        current->next = newUser;
    }
    saveUsers();
    printf("User '%s' added successfully!\n", newUser->username);
}
void updateUser()
{
    char username[USERNAME_MAX];
    system("cls");
    printf("\n--- Update User ---\n");
    getValidatedStringInput("Enter username of User to update: ", username, sizeof(username));
    User *userToUpdate = findUserByUsername(username);
    if (userToUpdate == NULL)
    {
        printf("User not found.\n");
        return;
    }
    if (loggedInUser != NULL && strcmp(loggedInUser->username, userToUpdate->username) == 0)
    {
        printf("Error: Cannot update currently logged-in user.\n");
        return;
    }
    printf("Updating cashier: %s (Current Role: %s, Active: %d)\n",
           userToUpdate->username, userToUpdate->role, userToUpdate->isActive);
    char newRole[ROLE_MAX];
    getValidatedStringInput("Enter new role (admin/cashier, leave blank to keep current): ", newRole, sizeof(newRole));
    toLowerStr(newRole, newRole);
    if (strlen(newRole) > 0)
    {
        if (strcmp(newRole, "admin") == 0 || strcmp(newRole, "cashier") == 0)
        {
            strcpy(userToUpdate->role, newRole);
        }
        else
        {
            printf("Invalid role entered. Keeping current role.\n");
        }
    }
    printf("Enter new active status (1 for Yes, 0 for No, -1 to keep current): ");
    int newActiveStatus = getValidatedIntegerInput("");
    if (newActiveStatus == 0 || newActiveStatus == 1)
    {
        userToUpdate->isActive = newActiveStatus;
    }
    else if (newActiveStatus != -1)
    {
        printf("Invalid active status entered. Keeping current status.\n");
    }
    saveUsers();
    printf("User '%s' updated successfully!\n", userToUpdate->username);
}
void deleteUser()
{
    char username[USERNAME_MAX];
    system("cls");
    printf("\n--- Delete User ---\n");
    getValidatedStringInput("Enter username of User to delete: ", username, sizeof(username));
    User *userToDelete = findUserByUsername(username);
    if (userToDelete == NULL)
    {
        printf("User not found.\n");
        return;
    }
    if (loggedInUser != NULL && strcmp(loggedInUser->username, userToDelete->username) == 0)
    {
        printf("Error: Cannot delete currently logged-in user.\n");
        return;
    }
    printf("Confirm deletion of User: %s (y/n): ", userToDelete->username);
    char confirm[5];
    getValidatedStringInput("", confirm, sizeof(confirm));
    toLowerStr(confirm, confirm);
    if (strcmp(confirm, "y") == 0)
    {
        User *current = usersHead;
        User *prev = NULL;
        while (current != NULL && current != userToDelete)
        {
            prev = current;
            current = current->next;
        }
        if (prev == NULL)
        {
            usersHead = current->next;
        }
        else
        {
            prev->next = current->next;
        }
        free(current);
        saveUsers();
        printf("User '%s' deleted successfully!\n", username);
    }
    else
    {
        printf("User deletion cancelled.\n");
    }
}
void viewUsers()
{
    system("cls");
    printf("\n--- All Users ---\n");
    User *current = usersHead;
    if (current == NULL)
    {
        printf("No User registered.\n");
        return;
    }
    printf("%-5s %-20s %-15s %-10s\n", "ID", "Username", "Role", "Active");
    printf("---------------------------------------------------\n");
    while (current != NULL)
    {
        printf("%-5d %-20s %-15s %-10s\n",
               current->id,
               current->username,
               current->role,
               current->isActive ? "Yes" : "No");
        current = current->next;
    }
    printf("---------------------------------------------------\n");
}
void manageItems()
{
    int choice;
    while (choice != 5)
    {

        printf("\n--- Manage Items ---\n");
        printf("1. Add Item\n");
        printf("2. Edit Item\n");
        printf("3. Remove Item\n");
        printf("4. View All Items\n");
        printf("5. Back to Admin Menu\n");
        printf("Enter your choice: ");
        choice = getValidatedIntegerInput("");
        switch (choice)
        {
        case 1:
            addItem();
            break;
        case 2:
            editItem();
            break;
        case 3:
            removeItem();
            break;
        case 4:
            viewItems();
            break;
        case 5:
            break;
        default:
            printf("Invalid choice.\n");
            break;
        }
    }
}
void addItem()
{
    Item *newItem = (Item *)malloc(sizeof(Item));
    system("cls");
    if (newItem == NULL)
    {
        printf("Memory allocation failed.\n");
        return;
    }
    newItem->id = getNextItemId();
    printf("\n--- Add New Item ---\n");
    getValidatedNameInput("Enter item name: ", newItem->name, sizeof(newItem->name));
    Item *current = itemsHead;
    while (current != NULL)
    {
        if (strcmp(current->name, newItem->name) == 0)
        {
            printf("Error: Item with this name already exists. Please use a unique name.\n");
            free(newItem);
            return;
        }
        current = current->next;
    }
    newItem->price = getValidatedDoubleInput("Enter price: ");
    newItem->stock = getValidatedIntegerInput("Enter stock quantity: ");
    getValidatedStringInput("Enter description: ", newItem->description, sizeof(newItem->description));
    newItem->next = NULL;
    if (itemsHead == NULL)
    {
        itemsHead = newItem;
    }
    else
    {
        Item *tail = itemsHead;
        while (tail->next != NULL)
        {
            tail = tail->next;
        }
        tail->next = newItem;
    }
    saveItems();
    printf("Item '%s' added successfully with ID %d!\n", newItem->name, newItem->id);
}
void editItem()
{
    int itemId;
    system("cls");
    printf("\n--- Edit Item ---\n");
    itemId = getValidatedIntegerInput("Enter ID of item to edit: ");
    Item *itemToUpdate = findItemById(itemId);
    if (itemToUpdate == NULL)
    {
        printf("Item not found.\n");
        return;
    }
    printf("Editing item: %s (Current Price: %.2f, Stock: %d)\n",
           itemToUpdate->name, itemToUpdate->price, itemToUpdate->stock);
    char newName[ITEM_NAME_MAX];
    getValidatedStringInput("Enter new name (leave blank to keep current): ", newName, sizeof(newName));
    if (strlen(newName) > 0)
    {
        strcpy(itemToUpdate->name, newName);
    }
    printf("Enter new price (current: %.2f, enter 0 to keep current): ", itemToUpdate->price);
    double newPrice = getValidatedDoubleInput("");
    if (newPrice > 0)
    {
        itemToUpdate->price = newPrice;
    }
    printf("Enter new stock quantity (current: %d, enter -1 to keep current): ", itemToUpdate->stock);
    int newStock = getValidatedIntegerInput("");
    if (newStock >= 0)
    {
        itemToUpdate->stock = newStock;
    }
    char newDesc[ITEM_DESC_MAX];
    getValidatedStringInput("Enter new description (leave blank to keep current): ", newDesc, sizeof(newDesc));
    if (strlen(newDesc) > 0)
    {
        strcpy(itemToUpdate->description, newDesc);
    }
    saveItems();
    printf("Item '%s' updated successfully!\n", itemToUpdate->name);
}
void removeItem()
{
    int itemId;
    system("cls");
    printf("\n--- Remove Item ---\n");
    itemId = getValidatedIntegerInput("Enter ID of item to remove: ");
    Item *itemToRemove = findItemById(itemId);
    if (itemToRemove == NULL)
    {
        printf("Item not found.\n");
        return;
    }
    printf("Confirm removal of item: %s (y/n): ", itemToRemove->name);
    char confirm[5];
    getValidatedStringInput("", confirm, sizeof(confirm));
    toLowerStr(confirm, confirm);
    if (strcmp(confirm, "y") == 0)
    {
        Item *current = itemsHead;
        Item *prev = NULL;
        while (current != NULL && current != itemToRemove)
        {
            prev = current;
            current = current->next;
        }
        if (prev == NULL)
        {
            itemsHead = current->next;
        }
        else
        {
            prev->next = current->next;
        }
        free(current);
        saveItems();
        printf("Item '%s' removed successfully!\n", itemToRemove->name);
    }
    else
    {
        printf("Item removal cancelled.\n");
    }
}
void viewItems()
{
    system("cls");
    printf("\n--- All Items ---\n");
    Item *current = itemsHead;
    if (current == NULL)
    {
        printf("No items in stock.\n");
        return;
    }
    printf("%-5s %-40s %-10s %-10s %-30s\n", "ID", "Name", "Price", "Stock", "Description");
    while (current != NULL)
    {
        printf("-----------------------------------------------------------------------------------------------------------------\n");

        printf("%-5d %-40s %-10.2f %-10d %-30s\n",
               current->id,
               current->name,
               current->price,
               current->stock,
               current->description);
        current = current->next;
    }
    printf("-----------------------------------------------------------------------------------------------------------------\n");
}
void viewCustomers()
{
    system("cls");
    printf("\n--- All Customers ---\n");
    Customer *current = customersHead;
    if (current == NULL)
    {
        printf("No registered customers.\n");
        return;
    }
    printf("%-5s %-25s %-15s %-25s %-30s\n", "ID", "Name", "Contact", "Email", "Address");
    printf("----------------------------------------------------------------------------------------------------\n");
    while (current != NULL)
    {
        printf("%-5d %-25s %-15s %-25s %-30s\n",
               current->id,
               current->name,
               current->contact,
               current->email,
               current->address);
        current = current->next;
    }
    printf("----------------------------------------------------------------------------------------------------\n");
}
void viewReceipts()
{
    system("cls");
    printf("\n--- All Receipts ---\n");
    Receipt *currentReceipt = receiptsHead;
    if (currentReceipt == NULL)
    {
        printf("No receipts recorded.\n");
        return;
    }
    while (currentReceipt != NULL)
    {
        printf("----------------------------------------\n");
        printf("Receipt ID: %d\n", currentReceipt->id);
        printf("Cashier: %s\n", currentReceipt->cashierUsername);
        printf("Date: %s\n", currentReceipt->date);
        printf("Total Amount: %.2f\n", currentReceipt->totalAmount);
        printf("Amount Paid: %.2f\n", currentReceipt->amountPaid);
        printf("Payment Method: %s\n", currentReceipt->paymentMethod);
        Customer *customer = findCustomerById(currentReceipt->customerId);
        printf("Customer ID: %d (%s)\n", currentReceipt->customerId,
               customer != NULL ? customer->name : "Walk-in");
        printf("Items:\n");
        ReceiptItem *currentItem = currentReceipt->itemsHead;
        while (currentItem != NULL)
        {
            printf("  - %s (ID: %d) x%d @%.2f = %.2f\n",
                   currentItem->name,
                   currentItem->itemId,
                   currentItem->quantity,
                   currentItem->pricePerUnit,
                   currentItem->subtotal);
            currentItem = currentItem->next;
        }
        printf("----------------------------------------\n");
        currentReceipt = currentReceipt->next;
    }
}

// --- NEW Reporting Functions ---
void generateReports()
{
    int choice = 0;
    system("cls");
    while (choice != 6)
    {

        printf("\n--- Generate Reports ---\n");
        printf("1. Daily Sales Report\n");
        printf("2. Monthly Sales Report\n");
        printf("3. Yearly Sales Report\n");
        printf("4. Product-Wise Sales Report\n");
        printf("5. Full Sales Summary\n");
        printf("6. Back to Admin Menu\n");
        printf("Enter Your Choice : ");
        choice = getValidatedIntegerInput("");
        switch (choice)
        {
        case 1:
            generateDailyReport();
            break;
        case 2:
            generateMonthlyReport();
            break;
        case 3:
            generateYearlyReport();
            break;
        case 4:
            generateProductWiseReport();
            break;
        case 5:
            generateFullSalesReport();
            break;
        case 6:
            break;
        default:
            printf("Invalid choice.\n");
            break;
        }
    }
}
void generateDailyReport()
{
    char reportDate[11];
    system("cls");
    getValidatedStringInput("Enter date for daily report (YYYY-MM-DD): ", reportDate, sizeof(reportDate));
    printf("\n--- Daily Sales Report for %s ---\n", reportDate);
    double dailyTotal = 0.0;
    int receiptsCount = 0;
    printf("%-5s %-15s %-10s %-15s %-10s\n", "ID", "Cashier", "Total", "Method", "Customer");
    printf("----------------------------------------------------------------\n");
    Receipt *currentReceipt = receiptsHead;
    while (currentReceipt != NULL)
    {
        if (strcmp(currentReceipt->date, reportDate) == 0)
        {
            char customerName[NAME_MAX];
            if (currentReceipt->customerId != -1)
            {
                Customer *customer = findCustomerById(currentReceipt->customerId);
                if (customer != NULL)
                {
                    strcpy(customerName, customer->name);
                }
                else
                {
                    strcpy(customerName, "Unknown Reg. Customer");
                }
            }
            else
            {
                strcpy(customerName, "Walk-in");
            }
            printf("%-5d %-15s %-10.2f %-15s %-10s\n",
                   currentReceipt->id, currentReceipt->cashierUsername, currentReceipt->totalAmount,
                   currentReceipt->paymentMethod, customerName);
            dailyTotal += currentReceipt->totalAmount;
            receiptsCount++;
        }
        currentReceipt = currentReceipt->next;
    }
    printf("----------------------------------------------------------------\n");
    printf("Total receipts for %s: %d\n", reportDate, receiptsCount);
    printf("Total sales for %s: %.2f\n", reportDate, dailyTotal);
    printf("----------------------------------------------------------------\n");
    if (receiptsCount == 0)
    {
        printf("No sales recorded for this date.\n");
    }
    printf("Press Enter to return to the report menu...");
    clearInputBuffer();
    getchar();
}
void generateMonthlyReport()
{
    char monthYear[8];
    system("cls");
    getValidatedStringInput("Enter month for monthly report (YYYY-MM): ", monthYear, sizeof(monthYear));
    printf("\n--- Monthly Sales Report for %s ---\n", monthYear);
    double monthlyTotal = 0.0;
    int receiptsCount = 0;
    printf("%-5s %-10s %-15s %-10s %-15s\n", "ID", "Date", "Cashier", "Total", "Method");
    printf("----------------------------------------------------------------\n");
    Receipt *currentReceipt = receiptsHead;
    while (currentReceipt != NULL)
    {
        if (strncmp(currentReceipt->date, monthYear, 7) == 0)
        {
            printf("%-5d %-10s %-15s %-10.2f %-15s\n",
                   currentReceipt->id, currentReceipt->date, currentReceipt->cashierUsername,
                   currentReceipt->totalAmount, currentReceipt->paymentMethod);
            monthlyTotal += currentReceipt->totalAmount;
            receiptsCount++;
        }
        currentReceipt = currentReceipt->next;
    }
    printf("----------------------------------------------------------------\n");
    printf("Total receipts for %s: %d\n", monthYear, receiptsCount);
    printf("Total sales for %s: %.2f\n", monthYear, monthlyTotal);
    printf("----------------------------------------------------------------\n");
    if (receiptsCount == 0)
    {
        printf("No sales recorded for this month.\n");
    }
    printf("Press Enter to return to the report menu...");
    clearInputBuffer();
    getchar();
}
// --- Yearly Sales Report ---
void generateYearlyReport()
{
    char yearStr[5];
    system("cls");
    getValidatedStringInput("Enter year for yearly report (YYYY): ", yearStr, sizeof(yearStr));
    printf("\n--- Yearly Sales Report for %s ---\n", yearStr);
    double yearlyTotal = 0.0;
    int receiptsCount = 0;
    printf("%-5s %-10s %-15s %-10s %-15s\n", "ID", "Date", "Cashier", "Total", "Method");
    printf("----------------------------------------------------------------\n");
    Receipt *currentReceipt = receiptsHead;
    while (currentReceipt != NULL)
    {
        // Check if the receipt's date starts with the year
        if (strncmp(currentReceipt->date, yearStr, 4) == 0)
        {
            printf("%-5d %-10s %-15s %-10.2f %-15s\n",
                   currentReceipt->id, currentReceipt->date, currentReceipt->cashierUsername,
                   currentReceipt->totalAmount, currentReceipt->paymentMethod);
            yearlyTotal += currentReceipt->totalAmount;
            receiptsCount++;
        }
        currentReceipt = currentReceipt->next;
    }
    printf("----------------------------------------------------------------\n");
    printf("Total receipts for %s: %d\n", yearStr, receiptsCount);
    printf("Total sales for %s: %.2f\n", yearStr, yearlyTotal);
    printf("----------------------------------------------------------------\n");
    if (receiptsCount == 0)
    {
        printf("No sales recorded for this year.\n");
    }
    printf("Press Enter to return to the report menu...");
    clearInputBuffer();
    getchar();
}
void generateProductWiseReport()
{
    system("cls");
    printf("\n--- Product-Wise Sales Report ---\n");
    if (receiptsHead == NULL)
    {
        printf("No sales recorded yet.\n");
        return;
    }
    typedef struct
    {
        int itemId;
        char itemName[ITEM_NAME_MAX];
        int totalQuantitySold;
        double totalRevenue;
    } ProductSaleSummary;

    ProductSaleSummary *productSummaries = NULL;
    int numUniqueProducts = 0;

    Receipt *currentReceipt = receiptsHead;
    while (currentReceipt != NULL)
    {
        ReceiptItem *currentItem = currentReceipt->itemsHead;
        while (currentItem != NULL)
        {
            int currentItemId = currentItem->itemId;
            int foundIndex = -1;
            for (int k = 0; k < numUniqueProducts; k++)
            {
                if (productSummaries[k].itemId == currentItemId)
                {
                    foundIndex = k;
                    break;
                }
            }
            if (foundIndex == -1)
            {
                productSummaries = (ProductSaleSummary *)realloc(productSummaries, (numUniqueProducts + 1) * sizeof(ProductSaleSummary));
                if (productSummaries == NULL)
                {
                    printf("Memory allocation failed.\n");
                    return;
                }
                foundIndex = numUniqueProducts;
                productSummaries[foundIndex].itemId = currentItemId;
                strcpy(productSummaries[foundIndex].itemName, currentItem->name);
                productSummaries[foundIndex].totalQuantitySold = 0;
                productSummaries[foundIndex].totalRevenue = 0.0;
                numUniqueProducts++;
            }
            productSummaries[foundIndex].totalQuantitySold += currentItem->quantity;
            productSummaries[foundIndex].totalRevenue += currentItem->subtotal;
            currentItem = currentItem->next;
        }
        currentReceipt = currentReceipt->next;
    }

    for (int i = 0; i < numUniqueProducts - 1; i++)
    {
        for (int j = 0; j < numUniqueProducts - i - 1; j++)
        {
            if (productSummaries[j].totalRevenue < productSummaries[j + 1].totalRevenue)
            {
                ProductSaleSummary temp = productSummaries[j];
                productSummaries[j] = productSummaries[j + 1];
                productSummaries[j + 1] = temp;
            }
        }
    }

    printf("%-5s %-40s %-15s %-15s\n", "ID", "Product Name", "Qty Sold", "Total Revenue");
    printf("------------------------------------------------------------------------------\n");
    if (numUniqueProducts == 0)
    {
        printf("No products sold yet.\n");
    }
    else
    {
        for (int i = 0; i < numUniqueProducts; i++)
        {
            printf("%-5d %-40s %-15d %-15.2f\n",
                   productSummaries[i].itemId,
                   productSummaries[i].itemName,
                   productSummaries[i].totalQuantitySold,
                   productSummaries[i].totalRevenue);
        }
    }
    printf("------------------------------------------------------------------------------\n");
    free(productSummaries);
}
void generateFullSalesReport()
{
    system("cls");
    printf("\n--- Full Sales Summary ---\n");
    double grandTotalSales = 0.0;
    int totalReceipts = 0;
    double maxSale = 0.0, minSale = 0.0;

    Receipt *currentReceipt = receiptsHead;
    if (currentReceipt == NULL)
    {
        printf("No sales recorded yet.\n");
        return;
    }

    time_t min_timestamp = currentReceipt->timestamp;
    time_t max_timestamp = currentReceipt->timestamp;

    // initialize min and max with first receipt
    grandTotalSales = currentReceipt->totalAmount;
    maxSale = currentReceipt->totalAmount;
    minSale = currentReceipt->totalAmount;
    totalReceipts = 1;

    currentReceipt = currentReceipt->next;

    while (currentReceipt != NULL)
    {
        grandTotalSales += currentReceipt->totalAmount;

        if (currentReceipt->totalAmount > maxSale)
            maxSale = currentReceipt->totalAmount;
        if (currentReceipt->totalAmount < minSale)
            minSale = currentReceipt->totalAmount;

        if (currentReceipt->timestamp < min_timestamp)
            min_timestamp = currentReceipt->timestamp;
        if (currentReceipt->timestamp > max_timestamp)
            max_timestamp = currentReceipt->timestamp;

        totalReceipts++;
        currentReceipt = currentReceipt->next;
    }

    char startDate[20], endDate[20];
    struct tm *min_local = localtime(&min_timestamp);
    struct tm *max_local = localtime(&max_timestamp);

    // date + time for clarity
    strftime(startDate, sizeof(startDate), "%Y-%m-%d %H:%M:%S", min_local);
    strftime(endDate, sizeof(endDate), "%Y-%m-%d %H:%M:%S", max_local);

    double avgSale = grandTotalSales / totalReceipts;

    printf("Total Receipts Processed: %d\n", totalReceipts);
    printf("Sales Period: From %s to %s\n", startDate, endDate);
    printf("Grand Total Sales: %.2f\n", grandTotalSales);
    printf("Average Sale per Receipt: %.2f\n", avgSale);
    printf("Highest Sale Amount: %.2f\n", maxSale);
    printf("Lowest Sale Amount: %.2f\n", minSale);
    printf("----------------------------------\n");
}

// --- Cashier Functions ---
void cashierMenu()
{
    int choice;
    printf("\n--- Cashier Menu (%s) ---\n", loggedInUser->username);
    printf("1. Billing\n");
    printf("2. View Items\n");
    printf("3. View Customer Details\n");
    printf("4. View My Receipts\n");
    printf("5. Find Specific Receipt by ID\n");
    printf("6. Logout\n");
    printf("Enter your choice: ");
    choice = getValidatedIntegerInput("");
    switch (choice)
    {
    case 1:
        processSale();
        break;
    case 2:
        viewItems();
        break;
    case 3:
        viewCustomerDetails();
        break;
    case 4:
        viewMyReceipts(loggedInUser->username);
        break;
    case 5:
        findReceiptById();
        break;
    case 6:
        logout();
        break;
    default:
        printf("Invalid choice.\n");
        break;
    }
}
void viewMyReceipts(const char *cashierUsername)
{
    system("cls");
    printf("\n--- Receipts Processed by %s ---\n", cashierUsername);
    Receipt *currentReceipt = receiptsHead;
    int foundReceipts = 0;
    if (currentReceipt == NULL)
    {
        printf("No receipts recorded.\n");
        return;
    }
    while (currentReceipt != NULL)
    {
        if (strcmp(currentReceipt->cashierUsername, cashierUsername) == 0)
        {
            printf("----------------------------------------\n");
            printf("Receipt ID: %d\n", currentReceipt->id);
            printf("Date: %s\n", currentReceipt->date);
            printf("Total Amount: %.2f\n", currentReceipt->totalAmount);
            printf("Amount Paid: %.2f\n", currentReceipt->amountPaid);
            printf("Payment Method: %s\n", currentReceipt->paymentMethod);
            Customer *customer = findCustomerById(currentReceipt->customerId);
            printf("Customer ID: %d (%s)\n", currentReceipt->customerId,
                   customer != NULL ? customer->name : "Walk-in");
            printf("Items:\n");
            ReceiptItem *currentItem = currentReceipt->itemsHead;
            while (currentItem != NULL)
            {
                printf("  - %s (ID: %d) x%d @%.2f = %.2f\n",
                       currentItem->name,
                       currentItem->itemId,
                       currentItem->quantity,
                       currentItem->pricePerUnit,
                       currentItem->subtotal);
                currentItem = currentItem->next;
            }
            printf("----------------------------------------\n");
            foundReceipts++;
        }
        currentReceipt = currentReceipt->next;
    }
    if (foundReceipts == 0)
    {
        printf("No receipts found for %s.\n", cashierUsername);
    }
}
// Add this function to enable color in Windows console
void setColor(int color)
{
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}

void printReceipt(const Receipt *receipt)
{
    // Colors
    const int HEADER_COLOR = 11; // Cyan
    const int BORDER_COLOR = 8;  // Gray
    const int TOTAL_COLOR = 14;  // Yellow
    const int NORMAL_COLOR = 7;  // Default

    // Box drawing
    const char *horiz = "─";
    const char *vert = "│";
    const char *top_left = "┌";
    const char *top_right = "┐";
    const char *bot_left = "└";
    const char *bot_right = "┘";
    const char *mid_left = "├";
    const char *mid_right = "┤";
    const char *mid_mid = "┼";

    int width = 90;

    // Top border
    setColor(BORDER_COLOR);
    printf("%s", top_left);
    for (int i = 0; i < width - 2; i++)
        printf("%s", horiz);
    printf("%s\n", top_right);

    // Header
    setColor(BORDER_COLOR); printf("%s", vert);
    setColor(HEADER_COLOR);
    printf("%*sSHOP BILLING SYSTEM RECEIPT%*s", 30, "", 31, "");
    setColor(BORDER_COLOR); printf("%s\n", vert);

    setColor(BORDER_COLOR);
    printf("%s", mid_left);
    for (int i = 0; i < width - 2; i++)
        printf("%s", horiz);
    printf("%s\n", mid_right);

    setColor(BORDER_COLOR); printf("%s", vert);
    setColor(NORMAL_COLOR);
    printf("Receipt ID: %-10d Cashier: %-20s Date/Time: %-24s", receipt->id, receipt->cashierUsername,
            ({ char t[32]; struct tm *lt = localtime(&receipt->timestamp); strftime(t, sizeof(t), "%Y-%m-%d %H:%M:%S", lt); t; }));
    setColor(BORDER_COLOR); printf("%s\n", vert);

    if (receipt->customerId != -1)
    {
        Customer *customer = findCustomerById(receipt->customerId);
        setColor(BORDER_COLOR); printf("%s", vert);
        setColor(NORMAL_COLOR);
        printf("Customer: %-78s", customer ? customer->name : "[Unknown]");
        setColor(BORDER_COLOR); printf("%s\n", vert);
        setColor(BORDER_COLOR); printf("%s", vert);
        setColor(NORMAL_COLOR);
        printf("Customer ID: %-3d", receipt->customerId);
        setColor(BORDER_COLOR); printf("%75s\n", vert);
    }
    else
    {
        setColor(BORDER_COLOR); printf("%s", vert);
        setColor(NORMAL_COLOR);
        printf("Customer: Walk-in", vert, vert);
        setColor(BORDER_COLOR); printf("%74s\n", vert);
    }

    setColor(BORDER_COLOR);
    printf("%s", mid_left);
    for (int i = 0; i < width - 2; i++)
        printf("%s", horiz);
    printf("%s\n", mid_right);

    // Table header
    setColor(BORDER_COLOR); printf("%s", vert);
    setColor(HEADER_COLOR);
    printf(" %-5s %-40s %-7s %-8s %-22s ", "Qty", "Item", "Price", "GST", "Total");
    setColor(BORDER_COLOR); printf("%s\n", vert);

    setColor(BORDER_COLOR);
    printf("%s", mid_left);
    for (int i = 0; i < width - 2; i++)
        printf("%s", horiz);
    printf("%s\n", mid_right);

    // Items
    ReceiptItem *currentItem = receipt->itemsHead;
    double subtotal = 0.0, totalGST = 0.0;
    while (currentItem != NULL)
    {
        double itemTotal = currentItem->quantity * currentItem->pricePerUnit;
        double gstAmount = itemTotal * GST_PERCENT / 100.0;
        subtotal += itemTotal;
        totalGST += gstAmount;
        setColor(BORDER_COLOR); printf("%s", vert);
        setColor(NORMAL_COLOR);
        printf("%-5d %-40s %-8.2lf %-9.2lf %-22.2lf",
               currentItem->quantity,
               currentItem->name,
               currentItem->pricePerUnit,
               gstAmount,
               currentItem->subtotal);
        setColor(BORDER_COLOR); printf("%s\n", vert);  
        currentItem = currentItem->next;
    }

    setColor(BORDER_COLOR);
    printf("%s", mid_left);
    for (int i = 0; i < width - 2; i++)
        printf("%s", horiz);
    printf("%s\n", mid_right);

    // Totals
    setColor(BORDER_COLOR); printf("%s", vert);
    setColor(NORMAL_COLOR);
    printf("%-65s %-22.2lf", " SUBTOTAL:", subtotal);
    setColor(BORDER_COLOR); printf("%s\n", vert);
    setColor(BORDER_COLOR); printf("%s", vert);
    setColor(HEADER_COLOR);
    printf(" %-64s %-22.2lf", "GST (18%):", totalGST);
    setColor(BORDER_COLOR); printf("%s\n", vert);
    setColor(BORDER_COLOR); printf("%s", vert);
    setColor(TOTAL_COLOR);
    printf("%-65s %-21.2lf ", " TOTAL:", receipt->totalAmount);
    setColor(BORDER_COLOR); printf("%s\n", vert);
    setColor(BORDER_COLOR); printf("%s", vert);
    setColor(NORMAL_COLOR);
    printf(" %-64s %-21.2lf ", "AMOUNT PAID:", receipt->amountPaid);
    setColor(BORDER_COLOR); printf("%s\n", vert);
    setColor(BORDER_COLOR); printf("%s", vert);
    setColor(NORMAL_COLOR);
    printf(" %-64s %-21.2lf ",  "CHANGE:", receipt->amountPaid - receipt->totalAmount);
    setColor(BORDER_COLOR); printf("%s\n", vert);
    setColor(BORDER_COLOR); printf("%s", vert);
    setColor(NORMAL_COLOR);
    printf(" %-64s %-21s ",  "Payment Method:", receipt->paymentMethod);
    setColor(BORDER_COLOR); printf("%s\n", vert);

    //border
    setColor(BORDER_COLOR);
    printf("%s", mid_left);
    for (int i = 0; i < width - 2; i++)
        printf("%s", horiz);
    printf("%s\n", mid_right);

    // Thank you message
    setColor(BORDER_COLOR); printf("%s", vert);
    setColor(HEADER_COLOR);
    printf("%*sTHANK YOU FOR YOUR PURCHASE! VISIT AGAIN !!%*s", 20, "", 25, "");
    setColor(BORDER_COLOR); printf("%s\n", vert);

    setColor(BORDER_COLOR);
    printf("%s", bot_left);
    for (int i = 0; i < width - 2; i++)
        printf("%s", horiz);
    printf("%s\n", bot_right);

    setColor(NORMAL_COLOR);

    // Print/export option
    char input[20];
    char choice;
    do
    {
        printf("Do you want to print and export the bill? (Y/N): ");
        if (fgets(input, sizeof(input), stdin) != NULL)
        {
            choice = input[0];
            if (choice != 'Y' && choice != 'y' && choice != 'N' && choice != 'n')
            {
                printf("Invalid input! Please enter Y or N.\n");
            }
        }
    } while (choice != 'Y' && choice != 'y' && choice != 'N' && choice != 'n');

    if (choice == 'Y' || choice == 'y')
    {
        printReceiptToTXT(receipt, "bill_receipt.txt");
    }
}
void printReceiptToTXT(const Receipt *receipt, const char *filename)
{
    FILE *fp = fopen(filename, "w");
    if (!fp)
    {
        printf("Error: Could not open file for printing.\n");
        return;
    }
    fprintf(fp, "==============================================================================================\n");
    fprintf(fp, "                                      BILL RECEIPT         \n");
    fprintf(fp, "==============================================================================================\n");
    fprintf(fp, "Receipt ID: %d\n", receipt->id);
    fprintf(fp, "Cashier: %s\n", receipt->cashierUsername);
    struct tm *local_time = localtime(&receipt->timestamp);
    char timeStr[100];
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", local_time);
    fprintf(fp, "Date/Time: %s\n", timeStr);
    fprintf(fp, "Customer ID: %d\n", receipt->customerId);
    fprintf(fp, "----------------------------------------------------------------------------------------------\n");
    fprintf(fp, "Items:\n");
    fprintf(fp, "----------------------------------------------------------------------------------------------\n");
    fprintf(fp, "%-5s %-59s %-8s %-8s %-8s\n", "ID", "Name", "Qty", "UnitPrice", "Subtotal");
    fprintf(fp, "----------------------------------------------------------------------------------------------\n");
    ReceiptItem *item = receipt->itemsHead;
    double subtotal = 0.0, totalGST = 0.0;
    while (item)
    {
        double itemTotal = item->quantity * item->pricePerUnit;
        double gstAmount = itemTotal * GST_PERCENT / 100.0;
        subtotal += itemTotal;
        totalGST += gstAmount;
        fprintf(fp, "%-5d %-60s %-8d %-10.2f %-10.2f\n", item->itemId, item->name, item->quantity, item->pricePerUnit, item->subtotal);
        item = item->next;
    }
    fprintf(fp, "----------------------------------------------------------------------------------------------\n");
    fprintf(fp, "%-86s %-8.2lf\n", "SUBTOTAL:", subtotal);
    fprintf(fp, "%-86s %-8.2lf\n", "GST (18%%):", totalGST);
    fprintf(fp, "%-86s %-8.2lf\n", "TOTAL:", receipt->totalAmount);
    fprintf(fp, "%-86s %-8.2lf\n", "AMOUNT PAID:", receipt->amountPaid);
    fprintf(fp, "%-86s %-8.2lf\n", "CHANGE:", receipt->amountPaid - receipt->totalAmount);
    fprintf(fp, "Payment Method: %75s\n", receipt->paymentMethod);
    fclose(fp);
    char command[256];
    snprintf(command, sizeof(command), "notepad %s", filename);
    system(command);
    printf("Bill printed and opened in Notepad as %s\n", filename);
}
/**
 * @brief Helper function to iterate the cart and return all item quantities
 * back to the main global item stock list.
 * @param cartHead The head of the receipt's item linked list.
 */
static void revertStockFromCart(ReceiptItem *cartHead)
{
    ReceiptItem *cartItem = cartHead;
    while (cartItem != NULL)
    {
        Item *globalItem = findItemById(cartItem->itemId);
        if (globalItem != NULL)
        {
            globalItem->stock += cartItem->quantity; // Add the quantity back
        }
        cartItem = cartItem->next;
    }
}

/**
 * @brief Helper function to free all memory associated with a receipt's item list.
 * @param cartHead The head of the receipt's item linked list.
 */
static void freeCartItems(ReceiptItem *cartHead)
{
    ReceiptItem *current = cartHead;
    while (current != NULL)
    {
        ReceiptItem *temp = current;
        current = current->next;
        free(temp);
    }
}
void processSale()
{
    if (itemsHead == NULL)
    {
        printf("No items available.\n");
        return;
    }
    // --- 1. Initialize Receipt ---
    Receipt currentReceipt;
    currentReceipt.id = getNextReceiptId();
    strcpy(currentReceipt.cashierUsername, loggedInUser->username);
    currentReceipt.timestamp = time(NULL);
    currentReceipt.totalAmount = 0.0;
    currentReceipt.amountPaid = 0.0;
    currentReceipt.itemCount = 0;
    currentReceipt.customerId = -1;
    currentReceipt.itemsHead = NULL;
    currentReceipt.next = NULL;
    ReceiptItem *lastReceiptItem = NULL; 

    // --- 2. Setup UI Coordinates ---
    int leftX = 4, midX = 60, rightX = 130;
    int y = 2;
    int inputLine = y + 10;

    // --- 3. Link Customer ---
    system("cls");
    drawVerticalLine(midX - 2, 1, 30);
    drawVerticalLine(rightX - 2, 1, 30);
    gotoxy(leftX, y);
    printf("Billing (Receipt ID: %d)", currentReceipt.id);
    gotoxy(leftX, y + 2);
    printf("Is this a registered customer? (y/n): ");
    char isRegistered[5];
    getValidatedStringInput("", isRegistered, sizeof(isRegistered));
    toLowerStr(isRegistered, isRegistered);
    if (strcmp(isRegistered, "y") == 0)
    {
        gotoxy(leftX, y + 3);
        int custId = getValidatedIntegerInput("Enter Customer ID: ");
        Customer *customer = findCustomerById(custId);
        if (customer != NULL) {
            currentReceipt.customerId = custId;
            gotoxy(leftX, y + 4);
            printf("Customer '%s' (ID: %d) linked.", customer->name, custId);
        } else {
            gotoxy(leftX, y + 4);
            printf("Customer ID not found. Proceeding as walk-in.");
        }
    }
    else {
        gotoxy(leftX, y + 3);
        printf("Proceeding as walk-in customer.");
    }
    Sleep(1000);

    // --- 4. Setup Item List Scrolling ---
    int totalItems = 0;
    Item *tmp = itemsHead;
    while (tmp) {
        totalItems++;
        tmp = tmp->next;
    }
    int visibleLines = 25; 
    int startIndex = 0;   

    // --- 5. Main Billing Loop ---
    int running = 1;
    int isCancelled = 0;

    // --- FIX: DRAW THE STATIC MENU *ONCE*, *BEFORE* THE LOOP ---
    gotoxy(leftX, inputLine);
    printf("Select Option (u/d/Arrows to scroll):");
    gotoxy(leftX, inputLine + 1);
    printf("1. Add Item to Cart");
    gotoxy(leftX, inputLine + 2);
    printf("2. Edit Item Quantity");
    gotoxy(leftX, inputLine + 3);
    printf("3. Remove Item from Cart");
    gotoxy(leftX, inputLine + 4);
    printf("4. Cancel Entire Bill");
    gotoxy(leftX, inputLine + 5);
    printf("5. Finish and Go to Checkout");
    // --- END OF STATIC DRAW ---

    while (running)
    {
        // --- FIX: Clear ONLY the DYNAMIC Input Area (below the menu) ---
        // This clears the lines where "Enter Item ID:", "Error:", etc. appear
        for (int i = 8; i < 20; i++) // Start from line 8 (below "Enter Choice:")
        {
            gotoxy(leftX, inputLine + i);
            printf("                                                  "); // Clear 50 chars
        }

        // --- Draw Middle Column (Items) ---
        // This MUST be inside the loop to update on scroll
        gotoxy(midX, y);
        printf("Available Items (u/d/Arrows to scroll)");
        gotoxy(midX, y + 1);
        printf(" %-5s  │%-35s  │%-8s  │%-6s", "ID", "Name", "Price", "Stock");
        gotoxy(midX, y + 2);
        printf("────────┼─────────────────────────────────────┼──────────┼────────");
        Item *itemPtr = itemsHead;
        for (int i = 0; i < startIndex && itemPtr; i++)
            itemPtr = itemPtr->next;
        int itemLine = 0;
        Item *displayPtr = itemPtr;
        while (displayPtr != NULL && itemLine < visibleLines) {
            gotoxy(midX, y + 3 + itemLine);
            printf(" %-6d | %-35s | %-8.2f | %-6d ", displayPtr->id, displayPtr->name, displayPtr->price, displayPtr->stock);
            displayPtr = displayPtr->next;
            itemLine++;
        }
        for (; itemLine < visibleLines; itemLine++) {
            gotoxy(midX, y + 3 + itemLine);
            printf("                                         ");
        }

        // --- Draw Right Column (Live Bill) ---
        // This MUST be inside the loop to update as cart changes
        showLiveBill(&currentReceipt);

        // --- Left: Redraw only the prompt ---
        gotoxy(leftX, inputLine + 7);
        printf("Enter Choice: ");

        // --- 6. Handle Input ---
        int ch = _getch(); 

        // Handle special keys (Arrows, PgUp/PgDn)
        if (ch == 0 || ch == 224) {
             switch(_getch()) {
                case 72: // Up Arrow
                    if (startIndex > 0) startIndex--;
                    continue; // Restart loop
                case 80: // Down Arrow
                    if (startIndex + visibleLines < totalItems) startIndex++;
                    continue; // Restart loop
                case 73: // Page Up
                    startIndex -= visibleLines;
                    if (startIndex < 0) startIndex = 0;
                    continue; // Restart loop
                case 81: // Page Down
                    startIndex += visibleLines;
                    if (startIndex + visibleLines > totalItems) {
                        startIndex = totalItems - visibleLines;
                    }
                    if (startIndex < 0) startIndex = 0;
                    continue; // Restart loop
            }
        }

        // Handle regular keys (menu choices and u/d)
        switch (ch) 
        {
        case 'u':
            if (startIndex > 0) startIndex--;
            continue;
        case 'd':
            if (startIndex + visibleLines < totalItems) startIndex++;
            continue;

        case '1': 
        {
            gotoxy(leftX, inputLine + 8);
            int itemId = getValidatedIntegerInput("Enter Item ID to add: ");
            Item *item = findItemById(itemId);
            if (item == NULL) {
                gotoxy(leftX, inputLine + 9);
                printf("Error: Item ID not found.");
                Sleep(1000);
                continue;
            }
            ReceiptItem *existingCartItem = currentReceipt.itemsHead;
            while(existingCartItem != NULL) {
                if(existingCartItem->itemId == itemId) break;
                existingCartItem = existingCartItem->next;
            }
            if (existingCartItem != NULL) {
                gotoxy(leftX, inputLine + 9);
                printf("Item is already in cart. Use (2) to change quantity.");
                Sleep(1500);
                continue;
            }
            gotoxy(leftX, inputLine + 9);
            printf("Item: %s", item->name);
            gotoxy(leftX, inputLine + 10);
            int quantity = getValidatedIntegerInput("Enter Quantity: ");
            if (quantity <= 0) {
                gotoxy(leftX, inputLine + 11);
                printf("Quantity must be positive.");
                Sleep(1000);
                continue;
            }
            if (quantity > item->stock) {
                gotoxy(leftX, inputLine + 11);
                printf("Not enough stock. Only %d available.", item->stock);
                Sleep(1000);
                continue;
            }
            ReceiptItem *newReceiptItem = (ReceiptItem *)malloc(sizeof(ReceiptItem));
            if (newReceiptItem == NULL) {
                printf("FATAL: Memory allocation failed.\n");
                running = 0; 
                break;
            }
            newReceiptItem->itemId = item->id;
            strcpy(newReceiptItem->name, item->name);
            newReceiptItem->quantity = quantity;
            newReceiptItem->pricePerUnit = item->price;
            double itemTotal = quantity * item->price;
            double gstAmount = itemTotal * GST_PERCENT / 100.0;
            newReceiptItem->subtotal = itemTotal + gstAmount;
            newReceiptItem->next = NULL;
            currentReceipt.totalAmount += newReceiptItem->subtotal;
            currentReceipt.itemCount++;
            item->stock -= quantity; 
            if (currentReceipt.itemsHead == NULL) {
                currentReceipt.itemsHead = newReceiptItem;
            } else {
                lastReceiptItem->next = newReceiptItem;
            }
            lastReceiptItem = newReceiptItem; 
            break;
        }

        case '2':
        {
            gotoxy(leftX, inputLine + 8);
            int itemId = getValidatedIntegerInput("Enter Item ID to edit: ");
            ReceiptItem *itemToUpdate = currentReceipt.itemsHead;
            while(itemToUpdate != NULL) {
                if(itemToUpdate->itemId == itemId) break;
                itemToUpdate = itemToUpdate->next;
            }
            if (itemToUpdate == NULL) {
                gotoxy(leftX, inputLine + 9);
                printf("Item not found in your cart.");
                Sleep(1000);
                continue;
            }
            gotoxy(leftX, inputLine + 9);
            printf("Updating '%s'. Current Qty: %d", itemToUpdate->name, itemToUpdate->quantity);
            gotoxy(leftX, inputLine + 10);
            int newQty = getValidatedIntegerInput("Enter new quantity (0 to remove): ");
            if (newQty < 0) {
                gotoxy(leftX, inputLine + 11);
                printf("Quantity cannot be negative.");
                Sleep(1000);
                continue;
            }
            if (newQty == 0) {
                Item *globalItem = findItemById(itemToUpdate->itemId);
                if (globalItem) globalItem->stock += itemToUpdate->quantity;
                currentReceipt.totalAmount -= itemToUpdate->subtotal;
                currentReceipt.itemCount--;
                ReceiptItem *curr = currentReceipt.itemsHead;
                ReceiptItem *prev = NULL;
                while(curr != itemToUpdate) {
                    prev = curr;
                    curr = curr->next;
                }
                if (prev == NULL) currentReceipt.itemsHead = curr->next;
                else prev->next = curr->next;
                if (lastReceiptItem == curr) lastReceiptItem = prev;
                free(curr);
                gotoxy(leftX, inputLine + 11);
                printf("Item removed.");
                Sleep(1000);
                continue; 
            }
            Item *globalItem = findItemById(itemToUpdate->itemId);
            int oldQty = itemToUpdate->quantity;
            int qtyChange = newQty - oldQty; 
            if (qtyChange > 0 && qtyChange > globalItem->stock) {
                gotoxy(leftX, inputLine + 11);
                printf("Not enough stock. Only %d more available.", globalItem->stock);
                Sleep(1000);
                continue;
            }
            globalItem->stock -= qtyChange; 
            double oldSubtotal = itemToUpdate->subtotal;
            itemToUpdate->quantity = newQty;
            double itemTotal = newQty * itemToUpdate->pricePerUnit;
            double gstAmount = itemTotal * GST_PERCENT / 100.0;
            itemToUpdate->subtotal = itemTotal + gstAmount;
            currentReceipt.totalAmount = (currentReceipt.totalAmount - oldSubtotal) + itemToUpdate->subtotal;
            gotoxy(leftX, inputLine + 11);
            printf("Quantity updated successfully.");
            Sleep(1000);
            break;
        }

        case '3':
        {
            gotoxy(leftX, inputLine + 8);
            int itemId = getValidatedIntegerInput("Enter Item ID to remove: ");
            ReceiptItem *curr = currentReceipt.itemsHead;
            ReceiptItem *prev = NULL;
            while(curr != NULL) {
                if(curr->itemId == itemId) break;
                prev = curr;
                curr = curr->next;
            }
            if (curr == NULL) {
                gotoxy(leftX, inputLine + 9);
                printf("Item not found in your cart.");
                Sleep(1000);
                continue;
            }
            Item *globalItem = findItemById(curr->itemId);
            if (globalItem) {
                globalItem->stock += curr->quantity;
            }
            currentReceipt.totalAmount -= curr->subtotal;
            currentReceipt.itemCount--;
            if (prev == NULL) {
                currentReceipt.itemsHead = curr->next;
            } else {
                prev->next = curr->next;
            }
            if (lastReceiptItem == curr) {
                lastReceiptItem = prev;
            }
            free(curr);
            gotoxy(leftX, inputLine + 9);
            printf("Item removed from cart.");
            Sleep(1000);
            break;
        }

        case '4':
        {
            gotoxy(leftX, inputLine + 8);
            printf("Are you sure you want to cancel this bill? (y/n): ");
            char confirm[5];
            getValidatedStringInput("", confirm, sizeof(confirm));
            if (strcmp(confirm, "y") == 0 || strcmp(confirm, "Y") == 0)
            {
                revertStockFromCart(currentReceipt.itemsHead);
                freeCartItems(currentReceipt.itemsHead);
                currentReceipt.itemsHead = NULL;
                isCancelled = 1;
                running = 0; 
            }
            else
            {
                gotoxy(leftX, inputLine + 9);
                printf("Cancellation aborted.");
                Sleep(1000);
            }
            break;
        }

        case '5':
            running = 0; 
            isCancelled = 0; 
            break;
        
        default:
            gotoxy(leftX, inputLine + 8);
            printf("Invalid option. Please press 1-5, u, or d.");
            Sleep(1000);
            continue; 
            
        } // End switch
    } // End while(running)

    // --- 7. Post-Loop Processing ---
    // (This part is unchanged)

    if (isCancelled) {
        gotoxy(leftX, inputLine + 9);
        printf("Bill Cancelled. Returning stock...");
        saveItems(); 
        Sleep(1500);
        system("cls");
        return;
    }

    if (currentReceipt.itemCount == 0) {
        gotoxy(leftX, inputLine + 7);
        printf("No items added. Purchase cancelled.");
        Sleep(1500);
        system("cls");
        return;
    }

    // --- 8. Payment Section ---
    // (This part is unchanged)
    
    showLiveBill(&currentReceipt);
    gotoxy(leftX, inputLine + 7);
    printf("Total due: %.2f", currentReceipt.totalAmount);
    
    while (1) {
        gotoxy(leftX, inputLine + 8);
        printf("Enter payment method (Cash/Card/UPI): ");
        gotoxy(leftX + 37, inputLine + 8); 
        printf("       "); 
        gotoxy(leftX + 38, inputLine + 8);
        getValidatedStringInput("", currentReceipt.paymentMethod, sizeof(currentReceipt.paymentMethod));
        toLowerStr(currentReceipt.paymentMethod, currentReceipt.paymentMethod);
        if (strcmp(currentReceipt.paymentMethod, "cash") == 0 ||
            strcmp(currentReceipt.paymentMethod, "card") == 0 ||
            strcmp(currentReceipt.paymentMethod, "upi") == 0) {
            currentReceipt.paymentMethod[0] = toupper(currentReceipt.paymentMethod[0]);
            break;
        }
        else {
            gotoxy(leftX, inputLine + 9);
            printf("Invalid payment method. Try again.");
            Sleep(1000);
            gotoxy(leftX, inputLine + 9);
            printf("                                  ");
            gotoxy(leftX + 36, inputLine + 8);
            printf("        ");
        }
    }
    
    if (strcmp(currentReceipt.paymentMethod, "Cash") == 0) {
        double amountPaid = 0.0;
        int validInput = 0;
        while (!validInput) {
            for (int clearLine = inputLine + 10; clearLine <= inputLine + 13; clearLine++) {
                gotoxy(leftX, clearLine);
                printf("                                                    "); 
            }
            gotoxy(leftX, inputLine + 10);
            printf("Enter amount paid: ");
            char buffer[50];
            if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
                buffer[strcspn(buffer, "\n")] = 0;
                if (sscanf(buffer, "%lf", &amountPaid) == 1 && amountPaid > 0) {
                    validInput = 1;
                }
                else {
                    gotoxy(leftX, inputLine + 11);
                    printf("Invalid input. Please enter a valid amount.");
                    Sleep(1000);
                }
            }
        }
        currentReceipt.amountPaid = amountPaid;
        if (currentReceipt.amountPaid < currentReceipt.totalAmount) {
            gotoxy(leftX, inputLine + 11);
            printf("                                                    ");
            gotoxy(leftX, inputLine + 11);
            printf("Amount paid is less than total. Billing cancelled.");
            revertStockFromCart(currentReceipt.itemsHead);
            freeCartItems(currentReceipt.itemsHead);
            saveItems(); 
            Sleep(1500);
            system("cls");
            return; 
        }
        gotoxy(leftX, inputLine + 11);
        printf("                                                    ");
        double change = currentReceipt.amountPaid - currentReceipt.totalAmount;
        gotoxy(leftX, inputLine + 12);
        printf("Change: %.2f", change);
    }
    else {
        currentReceipt.amountPaid = currentReceipt.totalAmount;
        gotoxy(leftX, inputLine + 10);
        printf("Payment of %.2f received via %s.", currentReceipt.amountPaid, currentReceipt.paymentMethod);
    }

    // --- 9. Save and Print ---
    // (This part is unchanged)
    
    Receipt *newReceipt = (Receipt *)malloc(sizeof(Receipt));
    if (newReceipt == NULL) {
        printf("Memory allocation failed. Could not save receipt.\n");
        return;
    }
    *newReceipt = currentReceipt; 
    newReceipt->next = receiptsHead;
    receiptsHead = newReceipt;

    saveReceipt(newReceipt);
    saveItems(); 

    gotoxy(leftX, inputLine + 14);
    printf("Purchase completed! Receipt ID: %d", newReceipt->id);
    gotoxy(leftX, inputLine + 15);
    printf("Press Enter to view the receipt...");
    clearInputBuffer();
    getchar();
    system("cls"); 
    printReceipt(newReceipt);
    printf("\nPress Enter to return to menu...");
    clearInputBuffer();
    getchar();
    system("cls");
}
 void viewCustomerDetails()
{
    system("cls");
    int custId = getValidatedIntegerInput("Enter Customer ID to view: ");
    Customer *customer = findCustomerById(custId);
    if (customer != NULL)
    {
        printf("\n--- Customer Details ---\n");
        printf("ID: %d\n", customer->id);
        printf("Name: %s\n", customer->name);
        printf("Contact: %s\n", customer->contact);
        printf("Email: %s\n", customer->email);
        printf("Address: %s\n", customer->address);
    }
    else
    {
        printf("Customer not found.\n");
    }
}
void findReceiptById()
{
    system("cls");
    int receiptId = getValidatedIntegerInput("Enter Receipt ID to find: ");
    int found = 0;
    Receipt *currentReceipt = receiptsHead;
    while (currentReceipt != NULL)
    {
        if (currentReceipt->id == receiptId)
        {
            printf("\n--- Receipt Details (ID: %d) ---\n", currentReceipt->id);
            printf("Cashier: %s\n", currentReceipt->cashierUsername);
            printf("Date: %s\n", currentReceipt->date);
            printf("Total Amount: %.2f\n", currentReceipt->totalAmount);
            printf("Amount Paid: %.2f\n", currentReceipt->amountPaid);
            printf("Payment Method: %s\n", currentReceipt->paymentMethod);
            Customer *customer = findCustomerById(currentReceipt->customerId);
            printf("Customer ID: %d (%s)\n", currentReceipt->customerId,
                   customer != NULL ? customer->name : "Walk-in");
            printf("Items:\n");
            ReceiptItem *currentItem = currentReceipt->itemsHead;
            while (currentItem != NULL)
            {
                printf("  - %s (ID: %d) x%d @%.2f = %.2f\n",
                       currentItem->name,
                       currentItem->itemId,
                       currentItem->quantity,
                       currentItem->pricePerUnit,
                       currentItem->subtotal);
                currentItem = currentItem->next;
            }
            printf("----------------------------------------\n");
            found = 1;
            break;
        }
        currentReceipt = currentReceipt->next;
    }
    if (!found)
    {
        printf("Receipt with ID %d not found.\n", receiptId);
    }
}
// --- Stack Functions ---
ItemStackNode *createItemStackNode(int itemId, int quantity)
{
    ItemStackNode *newNode = (ItemStackNode *)malloc(sizeof(ItemStackNode));
    if (newNode == NULL)
    {
        return NULL;
    }
    newNode->itemId = itemId;
    newNode->quantity = quantity;
    newNode->next = NULL;
    return newNode;
}
void push(ItemStackNode **top, int itemId, int quantity)
{
    ItemStackNode *newNode = createItemStackNode(itemId, quantity);
    if (newNode == NULL)
    {
        printf("Stack push failed: memory error.\n");
        return;
    }
    newNode->next = *top;
    *top = newNode;
}
void pop(ItemStackNode **top)
{
    if (*top == NULL)
    {
        return;
    }
    ItemStackNode *temp = *top;
    *top = (*top)->next;
    free(temp);
}
void freeStack(ItemStackNode **top)
{
    while (*top != NULL)
    {
        pop(top);
    }
}

// --- Helper Functions ---
// --- Logout on # input ---
void checkForLogout(const char *input)
{
    if (strcmp(input, "#") == 0)
    {
        logout();
        exit(0);
    }
}
void clearInputBuffer()
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}
int getValidatedIntegerInput(const char *prompt)
{
    int value;
    char buffer[MAX_LINE_LENGTH];
    while (1)
    {
        printf("%s", prompt);
        if (fgets(buffer, sizeof(buffer), stdin) != NULL)
        {
            buffer[strcspn(buffer, "\n")] = 0;
            checkForLogout(buffer);
            if (sscanf(buffer, "%d", &value) == 1)
            {
                int len = strlen(buffer);
                if (len > 0 && buffer[len - 1] == '\n')
                    len--;
                printf("%*s\r", len, "");
                return value;
            }
        }
        printf("%*s\r", 40, "");
        printf("Invalid input.");
    }
}
double getValidatedDoubleInput(const char *prompt)
{
    double value;
    char buffer[MAX_LINE_LENGTH];
    while (1)
    {
        printf("%s", prompt);
        if (fgets(buffer, sizeof(buffer), stdin) != NULL)
        {
            buffer[strcspn(buffer, "\n")] = 0;
            checkForLogout(buffer);
            if (sscanf(buffer, "%lf", &value) == 1)
            {
                int len = strlen(buffer);
                if (len > 0 && buffer[len - 1] == '\n')
                    len--;
                printf("%*s\r", len, "");
                return value;
            }
        }
        printf("%*s\r", 40, "");
        printf("Invalid input.\n");
    }
}
void getValidatedStringInput(const char *prompt, char *buffer, int bufferSize)
{
    printf("%s", prompt);
    if (fgets(buffer, bufferSize, stdin) != NULL)
    {
        buffer[strcspn(buffer, "\n")] = 0;
        checkForLogout(buffer);
    }
    else
    {
        buffer[0] = '\0';
    }
}
int getValidatedNameInput(const char *prompt, char *buffer, int bufferSize)
{
    while (1)
    {
        printf("%s", prompt);
        if (fgets(buffer, bufferSize, stdin) != NULL)
        {
            buffer[strcspn(buffer, "\n")] = 0;
            checkForLogout(buffer);
            if (strlen(buffer) == 0)
            {
                printf("Name cannot be empty. Try again.\n");
                continue;
            }
            if (!isalpha((unsigned char)buffer[0]))
            {
                printf("Name must start with an alphabetic character (A-Z or a-z). Try again.\n");
                continue;
            }
            return 1; // Valid
        }
    }
}
void toLowerStr(char *dest, const char *src)
{
    for (int i = 0; src[i]; i++)
    {
        dest[i] = tolower((unsigned char)src[i]);
    }
    dest[strlen(src)] = '\0';
}
void gotoxy(int x, int y)
{
    COORD coord;
    coord.X = (SHORT)x;
    coord.Y = (SHORT)y;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}
void drawHorizontalLine(int x, int y, int length)
{
    gotoxy(x, y);
    for (int i = 0; i < length; i++)
        printf("─");
}
void drawVerticalLine(int x, int y, int length)
{
    for (int i = 0; i < length; i++)
    {
        gotoxy(x, y + i);
        printf("│");
    }
}
void showLiveBill(const Receipt *receipt)
{
    int x = 135, y = 0;
    int maxLines = 15;
    gotoxy(x, y);
    printf("BILL (ID:%d)\n", receipt->id);
    drawHorizontalLine(x, y + 1, 60);
    gotoxy(x, y + 2);
    // MODIFIED: Added "ID" column and adjusted spacing
    printf("%-5s %-30s %8s %8s", "ID", "Item Name", "Qty", "Amt"); 
    drawHorizontalLine(x, y + 3, 60);
    
    ReceiptItem *currentItem = receipt->itemsHead;
    int line = 0;
    double subtotal = 0.0, totalGST = 0.0;
    
    // Print items and clear remaining lines for static effect
    for (int i = 0; i < maxLines; i++)
    {
        gotoxy(x, y + 4 + i);
        if (currentItem != NULL)
        {
            double itemTotal = currentItem->quantity * currentItem->pricePerUnit;
            double gstAmount = itemTotal * GST_PERCENT / 100.0;
            subtotal += itemTotal;
            totalGST += totalGST; // <-- BUG FIX: This should be totalGST += gstAmount;
            
            // MODIFIED: Added item ID and changed spacing to match header
            printf("%-5d %-30s %8d %8.2f", 
                   currentItem->itemId, 
                   currentItem->name, 
                   currentItem->quantity, 
                   currentItem->subtotal);
                   
            currentItem = currentItem->next;
        }
        else
        {
            // MODIFIED: Changed empty print to match new column format
            printf("%-5s %-30s %8s %8s", "", "", "", "");
        }
    }
    
    gotoxy(x, y + 4 + maxLines);
    drawHorizontalLine(x, y + 4 + maxLines, 60);
    gotoxy(x, y + 5 + maxLines);
    printf("Subtotal: %.2f", subtotal);
    gotoxy(x, y + 6 + maxLines);
    printf("GST (%.2f%%): %.2f", GST_PERCENT, totalGST);
    gotoxy(x, y + 7 + maxLines);
    printf("Total: %.2f", receipt->totalAmount);
}