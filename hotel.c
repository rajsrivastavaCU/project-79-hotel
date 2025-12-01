// Project 79: Digital Hotel Room Booking and Management System

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ROOMS 20      
#define NAME_LEN 50
#define ROOMS_FILE "rooms.dat"
#define CUST_FILE  "customers.dat"

typedef struct {
    int room_no;
    int type;       
    double rate;
    int status;     
    int customer_id; 
} Room;

typedef struct Customer {
    int id;
    char name[NAME_LEN];
    int room_no;
    int days;
    double bill;
    struct Customer *next;
} Customer;

/* Global (for simplicity) */
Room rooms[MAX_ROOMS];
int room_count = MAX_ROOMS;
Customer *customer_head = NULL;
int next_customer_id = 1;  

/* Forward declarations */
void init_rooms_if_needed();
void load_rooms();
void save_rooms();
void load_customers();
void save_customers();
void display_rooms();
void book_room();
void checkout_room();
void show_customers();
void generate_reports();
double compute_bill(int room_index, int days);
Customer* find_customer_by_room(int room_no);
void remove_customer_by_id(int id);
void free_customer_list();
void pause_and_clear();

/* ---------------- Implementation ---------------- */

void init_rooms_if_needed() {
    FILE *f = fopen(ROOMS_FILE, "rb");
    if (f) {
        fclose(f);
        load_rooms();
        return;
    }
    // Create default rooms and save
    for (int i = 0; i < room_count; ++i) {
        rooms[i].room_no = 100 + i;
        // simple pattern: first third single, second third double, last third deluxe
        if (i < room_count / 3) {
            rooms[i].type = 1; rooms[i].rate = 1000.0;
        } else if (i < 2 * room_count / 3) {
            rooms[i].type = 2; rooms[i].rate = 1800.0;
        } else {
            rooms[i].type = 3; rooms[i].rate = 3000.0;
        }
        rooms[i].status = 0;
        rooms[i].customer_id = -1;
    }
    save_rooms();
}

void load_rooms() {
    FILE *f = fopen(ROOMS_FILE, "rb");
    if (!f) { init_rooms_if_needed(); return; }
    size_t r = fread(&room_count, sizeof(int), 1, f);
    if (r != 1) {
        // older format (just array)
        fseek(f, 0, SEEK_SET);
        fread(rooms, sizeof(Room), MAX_ROOMS, f);
        room_count = MAX_ROOMS;
    } else {
        // file saved with count then array
        fread(rooms, sizeof(Room), room_count, f);
    }
    fclose(f);
}

void save_rooms() {
    FILE *f = fopen(ROOMS_FILE, "wb");
    if (!f) { perror("saving rooms"); return; }
    fwrite(&room_count, sizeof(int), 1, f);
    fwrite(rooms, sizeof(Room), room_count, f);
    fclose(f);
}

void load_customers() {
    FILE *f = fopen(CUST_FILE, "rb");
    if (!f) return;
    // read customers until EOF and build linked list
    Customer temp;
    Customer *last = NULL;
    while (fread(&temp, sizeof(Customer), 1, f) == 1) {
        Customer *node = (Customer*) malloc(sizeof(Customer));
        if (!node) { perror("malloc"); break; }
        *node = temp;
        node->next = NULL;
        if (!customer_head) {
            customer_head = node;
        } else {
            last->next = node;
        }
        last = node;
        if (node->id >= next_customer_id) next_customer_id = node->id + 1;
    }
    fclose(f);
}

void save_customers() {
    FILE *f = fopen(CUST_FILE, "wb");
    if (!f) { perror("saving customers"); return; }
    Customer *cur = customer_head;
    while (cur) {
        fwrite(cur, sizeof(Customer), 1, f);
        cur = cur->next;
    }
    fclose(f);
}

void display_rooms() {
    printf("\nRoom list:\n");
    printf("RoomNo\tType\tRate\tStatus\n");
    for (int i = 0; i < room_count; ++i) {
        printf("%d\t", rooms[i].room_no);
        if (rooms[i].type == 1) printf("Single\t");
        else if (rooms[i].type == 2) printf("Double\t");
        else printf("Deluxe\t");
        printf("%.2f\t", rooms[i].rate);
        printf("%s", rooms[i].status ? "Occupied\n" : "Vacant\n");
    }
}

void book_room() {
    int choice;
    display_rooms();
    printf("\nEnter room number to book: ");
    if (scanf("%d", &choice) != 1) { while (getchar() != '\n'); printf("Invalid.\n"); return; }
    int idx = -1;
    for (int i = 0; i < room_count; ++i) if (rooms[i].room_no == choice) idx = i;
    if (idx == -1) { printf("Room not found.\n"); return; }
    if (rooms[idx].status == 1) { printf("Room already occupied.\n"); return; }
    // gather customer info
    Customer *node = (Customer*) malloc(sizeof(Customer));
    if (!node) { perror("malloc"); return; }
    node->id = next_customer_id++;
    printf("Enter guest name (no spaces) : ");
    scanf("%s", node->name);
    printf("Enter number of days staying: ");
    scanf("%d", &node->days);
    node->room_no = rooms[idx].room_no;
    node->bill = compute_bill(idx, node->days);
    node->next = NULL;
    // add to list head for simplicity
    node->next = customer_head;
    customer_head = node;
    // update room
    rooms[idx].status = 1;
    rooms[idx].customer_id = node->id;
    save_rooms();
    save_customers();
    printf("Booking successful! Customer ID: %d, Bill: %.2f\n", node->id, node->bill);
}

double compute_bill(int room_index, int days) {
    double base = rooms[room_index].rate * days;
    // simple taxes/fees: 5% service + 18% Govt tax on base
    double service = 0.05 * base;
    double tax = 0.18 * base;
    return base + service + tax;
}

Customer* find_customer_by_room(int room_no) {
    Customer *cur = customer_head;
    while (cur) {
        if (cur->room_no == room_no) return cur;
        cur = cur->next;
    }
    return NULL;
}

void remove_customer_by_id(int id) {
    Customer *cur = customer_head, *prev = NULL;
    while (cur) {
        if (cur->id == id) {
            if (prev) prev->next = cur->next;
            else customer_head = cur->next;
            free(cur);
            return;
        }
        prev = cur;
        cur = cur->next;
    }
}

void checkout_room() {
    int rno;
    printf("Enter room number to checkout: ");
    if (scanf("%d", &rno) != 1) { while (getchar() != '\n'); printf("Invalid.\n"); return; }
    int idx = -1;
    for (int i = 0; i < room_count; ++i) if (rooms[i].room_no == rno) idx = i;
    if (idx == -1) { printf("Room not found.\n"); return; }
    if (rooms[idx].status == 0) { printf("Room is already vacant.\n"); return; }
    Customer *c = find_customer_by_room(rno);
    if (!c) {
        printf("Error: customer record not found for this room. Forcing checkout.\n");
        rooms[idx].status = 0;
        rooms[idx].customer_id = -1;
        save_rooms();
        return;
    }
    printf("Guest: %s\nDays stayed: %d\nAmount due: %.2f\n", c->name, c->days, c->bill);
    printf("Confirm checkout? (1=Yes / 0=No): ");
    int confirm;
    scanf("%d", &confirm);
    if (confirm == 1) {
        // add to revenue file (we will use customers file as record - here we'll just remove)
        int cid = c->id;
        remove_customer_by_id(cid);
        rooms[idx].status = 0;
        rooms[idx].customer_id = -1;
        save_rooms();
        save_customers();
        printf("Checked out and room freed.\n");
    } else {
        printf("Checkout cancelled.\n");
    }
}

void show_customers() {
    if (!customer_head) { printf("No current customers.\n"); return; }
    printf("\nCurrent Customers:\nID\tName\tRoom\tDays\tBill\n");
    Customer *cur = customer_head;
    while (cur) {
        printf("%d\t%s\t%d\t%d\t%.2f\n", cur->id, cur->name, cur->room_no, cur->days, cur->bill);
        cur = cur->next;
    }
}

void generate_reports() {
    int occ = 0;
    double total_revenue = 0.0;
    for (int i = 0; i < room_count; ++i) {
        if (rooms[i].status) occ++;
    }
    Customer *cur = customer_head;
    while (cur) { total_revenue += cur->bill; cur = cur->next; }
    double occ_percent = (100.0 * occ) / room_count;
    printf("\nREPORT:\nOccupied rooms: %d/%d (%.2f%%)\nCurrent revenue (from active guests): %.2f\n", occ, room_count, occ_percent, total_revenue);
}

void free_customer_list() {
    Customer *cur = customer_head;
    while (cur) {
        Customer *n = cur->next;
        free(cur);
        cur = n;
    }
    customer_head = NULL;
}

void pause_and_clear() {
    printf("\nPress Enter to continue...");
    while (getchar() != '\n'); // consume leftover if any
    getchar();
    // Not clearing screen for portability
}

int main() {
    init_rooms_if_needed();
    load_customers();

    int choice = -1;
    while (1) {
        printf("\n=== Hotel Management Menu ===\n");
        printf("1. Display Rooms\n");
        printf("2. Book Room (Check-in)\n");
        printf("3. Checkout Room\n");
        printf("4. Show Current Customers\n");
        printf("5. Generate Reports (occupancy & revenue)\n");
        printf("6. Save & Exit\n");
        printf("Enter choice: ");
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n');
            printf("Invalid input. Try again.\n");
            continue;
        }
        switch (choice) {
            case 1: display_rooms(); break;
            case 2: book_room(); break;
            case 3: checkout_room(); break;
            case 4: show_customers(); break;
            case 5: generate_reports(); break;
            case 6:
                save_rooms();
                save_customers();
                free_customer_list();
                printf("Saved. Exiting.\n");
                return 0;
            default:
                printf("Invalid choice.\n");
        }
    }
    return 0;
}