#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// Compilation command: gcc -Wall -Werror -std=gnu11 -O2 -lm main.c -o main

// ============================================================================
// CONSTANTS
// ============================================================================

#define MAX_INPUT_LENGTH 5000
#define HASH_TABLE_SIZE 10007

// ============================================================================
// DATA STRUCTURES
// ============================================================================

// Represents an ingredient with name and required quantity
typedef struct {
    char *name;
    int quantity;
} Ingredient;

// Represents a recipe with ingredients list
typedef struct Recipe {
    char *name;
    struct Recipe *next;
    Ingredient *ingredients;
    int ingredient_count;
} Recipe;

// Represents a batch of ingredients in warehouse with expiration date
typedef struct Batch {
    char *name;
    int quantity;
    int expiration_time;
    struct Batch *next;
} Batch;

// Represents an order with recipe, quantity, and weight
typedef struct Order {
    char *name;
    int quantity;
    int creation_time;
    Recipe *recipe;
    struct Order *next;
    int total_weight;
} Order;

// Queue structure for managing orders
typedef struct {
    Order *head;
    Order *tail;
} OrderQueue;

// Tracks total quantity of each ingredient across all batches
typedef struct TotalIngredient {
    char *name;
    int quantity;
    struct TotalIngredient *next;
} TotalIngredient;

// ============================================================================
// GLOBAL VARIABLES
// ============================================================================

int current_time = 0;

OrderQueue waiting_orders;     // Orders waiting for ingredients
OrderQueue ready_orders;        // Orders ready for delivery

Order *delivery_truck;          // Sorted list of orders on truck
Batch *warehouse[HASH_TABLE_SIZE];              // Hash table: ingredient name -> batches
Recipe *recipe_book[HASH_TABLE_SIZE];           // Hash table: recipe name -> recipes
TotalIngredient *ingredient_totals[HASH_TABLE_SIZE];  // Hash table: ingredient name -> total quantity

// ============================================================================
// HASH FUNCTION
// ============================================================================

// DJB2 hash function for strings
unsigned long hash_string(char *str, int length) {
    unsigned long hash = 5381;
    
    for (int i = 0; i < length; i++) {
        hash = ((hash << 5) + hash) + str[i];  // hash * 33 + char
    }
    
    return hash % HASH_TABLE_SIZE;
}

// ============================================================================
// MEMORY MANAGEMENT
// ============================================================================

void free_recipe(Recipe *recipe) {
    free(recipe->name);
    
    for (int i = 0; i < recipe->ingredient_count; i++) {
        free(recipe->ingredients[i].name);
    }
    
    free(recipe->ingredients);
    free(recipe);
}

void free_order_list(Order *list) {
    Order *temp;
    
    while (list != NULL) {
        temp = list;
        list = list->next;
        free(temp->name);
        free(temp);
    }
}

void free_recipe_list(Recipe *list) {
    Recipe *temp;
    
    while (list != NULL) {
        temp = list;
        list = list->next;
        free_recipe(temp);
    }
}

void free_batch_list(Batch *list) {
    Batch *temp;
    
    while (list != NULL) {
        temp = list;
        list = list->next;
        free(temp->name);
        free(temp);
    }
}

void free_all_recipes() {
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        if (recipe_book[i] != NULL) {
            free_recipe_list(recipe_book[i]);
        }
    }
}

// ============================================================================
// QUEUE OPERATIONS
// ============================================================================

// Add order to end of queue
void enqueue(OrderQueue *queue, Order *order) {
    if (queue->head == NULL) {
        queue->head = order;
        queue->tail = order;
        order->next = NULL;
        return;
    }
    
    queue->tail->next = order;
    queue->tail = order;
    queue->tail->next = NULL;
}

// Remove and return order from front of queue
Order *dequeue(OrderQueue *queue) {
    if (queue->head == NULL) {
        return NULL;
    }
    
    Order *temp = queue->head;
    queue->head = queue->head->next;
    
    if (queue->head == NULL) {
        queue->tail = NULL;
    }
    
    return temp;
}

// Insert order into queue sorted by creation time
void insert_order_sorted_by_time(OrderQueue *queue, Order *order) {
    if (queue->head == NULL) {
        enqueue(queue, order);
        return;
    }
    
    // Insert at head if earlier than first order
    if (order->creation_time < queue->head->creation_time) {
        order->next = queue->head;
        queue->head = order;
        return;
    }
    
    // Find correct position in sorted list
    Order *current = queue->head->next;
    Order *previous = queue->head;
    
    while (current != NULL) {
        if (order->creation_time < current->creation_time) {
            previous->next = order;
            order->next = current;
            return;
        }
        
        previous = current;
        current = current->next;
    }
    
    // Insert at end
    enqueue(queue, order);
}

// Find order in queue by name
Order *find_order_in_queue(OrderQueue *queue, char *name) {
    Order *current = queue->head;
    
    while (current != NULL) {
        if (strcmp(name, current->name) == 0) {
            return current;
        }
        current = current->next;
    }
    
    return NULL;
}

// Debug: print all orders in queue
void print_queue(OrderQueue *queue) {
    Order *current = queue->head;
    
    while (current != NULL) {
        printf("%d %s %d-> ", current->creation_time, current->name, current->total_weight);
        current = current->next;
    }
    
    printf("end\n");
}

// Calculate total weight of an order (sum of all ingredient quantities)
int calculate_order_weight(Order *order) {
    int weight = 0;
    
    for (int i = 0; i < order->recipe->ingredient_count; i++) {
        Ingredient ing = order->recipe->ingredients[i];
        weight += ing.quantity * order->quantity;
    }
    
    return weight;
}

// ============================================================================
// INGREDIENT TOTALS MANAGEMENT
// ============================================================================

void initialize_ingredient_totals() {
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        ingredient_totals[i] = NULL;
    }
}

// Debug: print all ingredient totals
void print_ingredient_totals() {
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        if (ingredient_totals[i] != NULL) {
            printf("%d | ", i);
            
            TotalIngredient *current = ingredient_totals[i];
            while (current != NULL) {
                printf("%s %d -> ", current->name, current->quantity);
                current = current->next;
            }
            
            printf("\n");
        }
    }
}

// Find total quantity tracking for an ingredient
TotalIngredient *find_ingredient_total(char *name) {
    int index = hash_string(name, strlen(name));
    
    if (ingredient_totals[index] == NULL) {
        return NULL;
    }
    
    TotalIngredient *current = ingredient_totals[index];
    
    while (current != NULL) {
        if (strcmp(name, current->name) == 0) {
            return current;
        }
        current = current->next;
    }
    
    return NULL;
}

// Add ingredient to totals tracking (hash table insert)
void add_ingredient_total(TotalIngredient *ingredient) {
    int index = hash_string(ingredient->name, strlen(ingredient->name));
    ingredient->next = ingredient_totals[index];
    ingredient_totals[index] = ingredient;
}

// ============================================================================
// WAREHOUSE MANAGEMENT
// ============================================================================

void initialize_warehouse() {
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        warehouse[i] = NULL;
    }
}

// Store batch in warehouse, sorted by expiration date (FIFO)
void store_batch(Batch *batch) {
    int index = hash_string(batch->name, strlen(batch->name));
    
    if (warehouse[index] == NULL) {
        warehouse[index] = batch;
        batch->next = NULL;
        return;
    }
    
    // Insert at head if expires earlier than first batch
    if (batch->expiration_time <= warehouse[index]->expiration_time) {
        batch->next = warehouse[index];
        warehouse[index] = batch;
        return;
    }
    
    // Find correct position in sorted list
    Batch *current = warehouse[index]->next;
    Batch *previous = warehouse[index];
    
    while (current != NULL) {
        if (batch->expiration_time <= current->expiration_time) {
            break;
        }
        
        previous = current;
        current = current->next;
    }
    
    previous->next = batch;
    batch->next = current;
}

// Remove expired or empty batches from a hash table slot
void clean_warehouse_slot(int index) {
    // Remove expired/empty batches from head
    while (warehouse[index] != NULL && 
           (warehouse[index]->quantity <= 0 || warehouse[index]->expiration_time <= current_time)) {
        Batch *temp = warehouse[index];
        warehouse[index] = warehouse[index]->next;
        
        TotalIngredient *total = find_ingredient_total(temp->name);
        total->quantity -= temp->quantity;
        
        free(temp->name);
        free(temp);
    }
    
    if (warehouse[index] == NULL) {
        return;
    }
    
    // Remove expired/empty batches from rest of list
    Batch *current = warehouse[index]->next;
    Batch *previous = warehouse[index];
    
    while (current != NULL) {
        if (current->quantity <= 0 || current->expiration_time <= current_time) {
            previous->next = current->next;
            
            TotalIngredient *total = find_ingredient_total(current->name);
            total->quantity -= current->quantity;
            
            free(current->name);
            free(current);
            current = previous->next;
        } else {
            previous = current;
            current = current->next;
        }
    }
}

// Remove all expired and empty batches from entire warehouse
void clean_entire_warehouse() {
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        if (warehouse[i] != NULL) {
            clean_warehouse_slot(i);
        }
    }
}

// Debug: print all batches in warehouse
void print_warehouse() {
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        if (warehouse[i] != NULL) {
            printf("%d | ", i);
            
            Batch *batch = warehouse[i];
            while (batch != NULL) {
                printf("%s %d %d -> ", batch->name, batch->quantity, batch->expiration_time);
                batch = batch->next;
            }
            
            printf("\n");
        }
    }
}

// ============================================================================
// RECIPE MANAGEMENT
// ============================================================================

void initialize_recipe_book() {
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        recipe_book[i] = NULL;
    }
}

// Find recipe in recipe book by name
Recipe *find_recipe(char *name) {
    int index = hash_string(name, strlen(name));
    
    if (recipe_book[index] == NULL) {
        return NULL;
    }
    
    Recipe *current = recipe_book[index];
    
    while (current != NULL) {
        if (strcmp(name, current->name) == 0) {
            return current;
        }
        current = current->next;
    }
    
    return NULL;
}

// Add recipe to recipe book (hash table insert)
void add_recipe(Recipe *recipe) {
    int index = hash_string(recipe->name, strlen(recipe->name));
    recipe->next = recipe_book[index];
    recipe_book[index] = recipe;
}

// Read recipe from input (parses ingredients from same line using strtok)
Recipe *read_recipe(char *name) {
    Recipe *recipe = (Recipe *)malloc(sizeof(Recipe));
    recipe->next = NULL;
    recipe->name = strdup(name);
    
    int length = 0;
    int capacity = 16;
    Ingredient *ingredients = (Ingredient *)malloc(sizeof(Ingredient) * capacity);
    
    char *token;
    
    // Parse ingredient pairs from the rest of the input line
    while ((token = strtok(NULL, " ")) != NULL) {
        Ingredient ing;
        ing.name = strdup(token);
        
        token = strtok(NULL, " ");
        ing.quantity = atoi(token);
        
        // Expand array if needed
        if (length == capacity) {
            capacity *= 2;
            ingredients = (Ingredient *)realloc(ingredients, sizeof(Ingredient) * capacity);
        }
        
        ingredients[length] = ing;
        length++;
    }
    
    recipe->ingredients = ingredients;
    recipe->ingredient_count = length;
    
    return recipe;
}

// Remove recipe from recipe book
void remove_recipe(char *name) {
    int index = hash_string(name, strlen(name));
    
    if (recipe_book[index] == NULL) {
        return;
    }
    
    // Remove from head
    if (strcmp(name, recipe_book[index]->name) == 0) {
        Recipe *temp = recipe_book[index];
        recipe_book[index] = recipe_book[index]->next;
        free_recipe(temp);
        printf("rimossa\n");
        return;
    }
    
    // Remove from rest of list
    Recipe *current = recipe_book[index]->next;
    Recipe *previous = recipe_book[index];
    
    while (current != NULL) {
        if (strcmp(name, current->name) == 0) {
            previous->next = current->next;
            free_recipe(current);
            printf("rimossa\n");
            return;
        }
        
        previous = current;
        current = current->next;
    }
}

// Debug: print all recipes
void print_recipe_book() {
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        if (recipe_book[i] != NULL) {
            printf("%d | ", i);
            
            Recipe *recipe = recipe_book[i];
            while (recipe != NULL) {
                printf("%s (%d ingredients) -> ", recipe->name, recipe->ingredient_count);
                recipe = recipe->next;
            }
            
            printf("\n");
        }
    }
}

// ============================================================================
// ORDER PROCESSING
// ============================================================================

// Check if all ingredients are available for an order
int check_ingredients_available(Order *order) {
    for (int i = 0; i < order->recipe->ingredient_count; i++) {
        Ingredient ing = order->recipe->ingredients[i];
        int needed = ing.quantity * order->quantity;
        
        TotalIngredient *total = find_ingredient_total(ing.name);
        
        if (total == NULL) {
            return 0;  // Ingredient not in warehouse
        }
        
        if (total->quantity < needed) {
            return 0;  // Not enough quantity
        }
    }
    
    return 1;  // All ingredients available
}

// Prepare order by consuming ingredients from warehouse (FIFO)
void prepare_order(Order *order) {
    for (int i = 0; i < order->recipe->ingredient_count; i++) {
        Ingredient ing = order->recipe->ingredients[i];
        int needed = ing.quantity * order->quantity;
        
        int index = hash_string(ing.name, strlen(ing.name));
        Batch *batch = warehouse[index];
        
        while (batch != NULL) {
            if (strcmp(ing.name, batch->name) == 0) {
                TotalIngredient *total = find_ingredient_total(ing.name);
                
                if (needed <= batch->quantity) {
                    // This batch has enough
                    batch->quantity -= needed;
                    total->quantity -= needed;
                    needed = 0;
                    clean_warehouse_slot(index);
                    break;
                } else {
                    // Use entire batch and continue to next
                    needed -= batch->quantity;
                    total->quantity -= batch->quantity;
                    batch->quantity = 0;
                }
            }
            batch = batch->next;
        }
    }
}

// Check waiting orders and move to ready if ingredients are now available
void check_waiting_orders() {
    if (waiting_orders.head == NULL) {
        return;
    }
    
    // Check orders at head of queue
    while (waiting_orders.head != NULL && check_ingredients_available(waiting_orders.head)) {
        prepare_order(waiting_orders.head);
        Order *order = dequeue(&waiting_orders);
        insert_order_sorted_by_time(&ready_orders, order);
    }
    
    if (waiting_orders.head == NULL) {
        return;
    }
    
    // Check rest of queue
    Order *current = waiting_orders.head->next;
    Order *previous = waiting_orders.head;
    
    while (current != NULL) {
        if (check_ingredients_available(current)) {
            prepare_order(current);
            
            Order *ready_order = current;
            previous->next = current->next;
            current = current->next;
            
            if (waiting_orders.tail == ready_order) {
                waiting_orders.tail = previous;
            }
            
            ready_order->next = NULL;
            insert_order_sorted_by_time(&ready_orders, ready_order);
        } else {
            previous = current;
            current = current->next;
        }
    }
}

// Process new order
void process_order(Order *order) {
    if (check_ingredients_available(order)) {
        prepare_order(order);
        enqueue(&ready_orders, order);
    } else {
        enqueue(&waiting_orders, order);
    }
}

// ============================================================================
// DELIVERY TRUCK OPERATIONS
// ============================================================================

// Debug: print orders on delivery truck
void print_delivery_truck() {
    if (delivery_truck == NULL) {
        printf("camioncino vuoto\n");
        return;
    }
    
    Order *current = delivery_truck;
    
    while (current != NULL) {
        printf("%d %s %d\n", current->creation_time, current->name, current->quantity);
        current = current->next;
    }
}

// Insert order into delivery truck sorted by weight (heaviest first)
void insert_into_truck(Order *order) {
    if (delivery_truck == NULL) {
        delivery_truck = order;
        order->next = NULL;
        return;
    }
    
    // Insert at head if heavier than first order
    if (order->total_weight > delivery_truck->total_weight) {
        order->next = delivery_truck;
        delivery_truck = order;
        return;
    }
    
    // Find correct position in sorted list
    Order *current = delivery_truck->next;
    Order *previous = delivery_truck;
    
    while (current != NULL) {
        if (order->total_weight > current->total_weight) {
            previous->next = order;
            order->next = current;
            return;
        }
        
        previous = current;
        current = current->next;
    }
    
    // Insert at end
    previous->next = order;
    order->next = NULL;
}

// Load delivery truck with ready orders up to capacity
void load_delivery_truck(int capacity) {
    int current_load = 0;
    
    // Clear previous truck contents
    free_order_list(delivery_truck);
    delivery_truck = NULL;
    
    Order *order = ready_orders.head;
    
    // Load orders while there's space
    while (order != NULL && current_load <= capacity - order->total_weight) {
        current_load += order->total_weight;
        order = dequeue(&ready_orders);
        insert_into_truck(order);
        order = ready_orders.head;
    }
    
    print_delivery_truck();
}

// ============================================================================
// MAIN PROGRAM
// ============================================================================

int main() {
    // Initialize all data structures
    initialize_recipe_book();
    initialize_warehouse();
    initialize_ingredient_totals();
    
    waiting_orders.head = NULL;
    waiting_orders.tail = NULL;
    ready_orders.head = NULL;
    ready_orders.tail = NULL;
    delivery_truck = NULL;
    
    // Read delivery truck configuration
    int delivery_frequency, truck_capacity;
    if (fscanf(stdin, "%d %d\n", &delivery_frequency, &truck_capacity) != 2) {
        return -1;
    }
    
    char input[MAX_INPUT_LENGTH];
    char *token, *name;
    int quantity, expiration;
    
    // Process commands
    while (fgets(input, MAX_INPUT_LENGTH, stdin) != NULL) {
        input[strcspn(input, "\n")] = 0;  // Remove newline
        
        // Check if it's time to send delivery truck
        if (current_time != 0 && (current_time % delivery_frequency) == 0) {
            load_delivery_truck(truck_capacity);
        }
        
        // Parse command
        token = strtok(input, " ");
        
        // ====================================================================
        // ADD RECIPE COMMAND
        // ====================================================================
        if (strcmp(token, "aggiungi_ricetta") == 0) {
            token = strtok(NULL, " ");
            Recipe *existing = find_recipe(token);
            
            if (existing == NULL) {
                Recipe *new_recipe = read_recipe(token);
                add_recipe(new_recipe);
                printf("aggiunta\n");
            } else {
                printf("ignorato\n");
            }
        }
        
        // ====================================================================
        // REMOVE RECIPE COMMAND
        // ====================================================================
        else if (strcmp(token, "rimuovi_ricetta") == 0) {
            token = strtok(NULL, " ");
            Recipe *existing = find_recipe(token);
            
            if (existing == NULL) {
                printf("non presente\n");
            } else {
                // Check if there are pending orders for this recipe
                Order *order = find_order_in_queue(&waiting_orders, token);
                
                if (order != NULL) {
                    printf("ordini in sospeso\n");
                } else {
                    order = find_order_in_queue(&ready_orders, token);
                    
                    if (order != NULL) {
                        printf("ordini in sospeso\n");
                    } else {
                        remove_recipe(token);
                    }
                }
            }
        }
        
        // ====================================================================
        // ORDER COMMAND
        // ====================================================================
        else if (strcmp(token, "ordine") == 0) {
            token = strtok(NULL, " ");
            quantity = atoi(strtok(NULL, " "));
            
            Recipe *recipe = find_recipe(token);
            
            if (recipe != NULL) {
                Order *new_order = (Order *)malloc(sizeof(Order));
                new_order->next = NULL;
                new_order->quantity = quantity;
                new_order->recipe = recipe;
                new_order->name = strdup(recipe->name);
                new_order->creation_time = current_time;
                new_order->total_weight = calculate_order_weight(new_order);
                
                process_order(new_order);
                printf("accettato\n");
            } else {
                printf("rifiutato\n");
            }
        }
        
        // ====================================================================
        // RESTOCK COMMAND
        // ====================================================================
        else if (strcmp(token, "rifornimento") == 0) {
            while ((token = strtok(NULL, " ")) != NULL) {
                name = token;
                token = strtok(NULL, " ");
                quantity = atoi(token);
                token = strtok(NULL, " ");
                expiration = atoi(token);
                
                // Only store if not expired and has positive quantity
                if (expiration > current_time && quantity > 0) {
                    Batch *new_batch = (Batch *)malloc(sizeof(Batch));
                    new_batch->next = NULL;
                    new_batch->name = strdup(name);
                    new_batch->quantity = quantity;
                    new_batch->expiration_time = expiration;
                    
                    store_batch(new_batch);
                    
                    // Update total quantities
                    TotalIngredient *total = find_ingredient_total(name);
                    
                    if (total == NULL) {
                        TotalIngredient *new_total = (TotalIngredient *)malloc(sizeof(TotalIngredient));
                        new_total->name = strdup(name);
                        new_total->quantity = quantity;
                        add_ingredient_total(new_total);
                    } else {
                        total->quantity += quantity;
                    }
                }
            }
            
            printf("rifornito\n");
            
            clean_entire_warehouse();
            check_waiting_orders();
        }
        
        // ====================================================================
        // UNKNOWN COMMAND
        // ====================================================================
        else {
            printf("errore\n");
        }
        
        current_time++;
    }
    
    // Send final delivery if needed
    if (current_time != 0 && (current_time % delivery_frequency) == 0) {
        load_delivery_truck(truck_capacity);
    }
    
    return 0;
}
