# Restaurant Order Management System

A C-based order fulfillment system that simulates a restaurant kitchen managing recipes, ingredient inventory, order preparation, and delivery logistics with real-time constraints.

## Overview

This project implements a complete order management pipeline that handles:
- Recipe management (adding/removing recipes with ingredient lists)
- Warehouse inventory with expiration tracking (FIFO)
- Order processing with ingredient availability checking
- Automatic delivery truck scheduling and loading optimization

The system uses efficient hash tables for O(1) average-case lookups and maintains sorted queues for optimal order processing and delivery.

## Features

### Recipe Management
- Add new recipes with multiple ingredients and quantities
- Remove recipes (with validation for pending orders)
- Hash-based recipe lookup for fast access

### Inventory Control
- Track ingredient batches with expiration dates
- FIFO (First-In-First-Out) consumption policy
- Automatic expiration cleanup
- Real-time quantity tracking across all batches

### Order Processing
- Accept orders for available recipes
- Automatic ingredient availability checking
- Queue orders waiting for ingredients
- Prepare orders immediately when ingredients become available
- Sort ready orders by creation time

### Delivery System
- Scheduled delivery truck departures
- Weight-based loading optimization (heaviest orders first)
- Capacity constraints
- Automatic loading of ready orders

## Data Structures

- **Hash Tables**: O(1) average lookup for recipes, ingredients, and warehouse batches
- **Sorted Linked Lists**: Maintain batches by expiration date, orders by time/weight
- **Queues**: FIFO management for waiting and ready orders
- **Global Time**: Discrete time steps for event-based simulation

## Input Format

### Initial Configuration
```
<delivery_frequency> <truck_capacity>
```

### Commands

**Add Recipe:**
```
aggiungi_ricetta <recipe_name>
<ingredient_count>
<ingredient_1> <quantity_1>
<ingredient_2> <quantity_2>
...
```

**Remove Recipe:**
```
rimuovi_ricetta <recipe_name>
```

**Place Order:**
```
ordine <recipe_name> <quantity>
```

**Restock Inventory:**
```
rifornimento <ingredient_1> <quantity_1> <expiration_1> <ingredient_2> <quantity_2> <expiration_2> ...
```

## Output Messages

- `aggiunta` - Recipe successfully added
- `ignorato` - Recipe already exists (add ignored)
- `rimossa` - Recipe successfully removed
- `non presente` - Recipe not found (for removal)
- `ordini in sospeso` - Cannot remove recipe (pending orders exist)
- `accettato` - Order accepted
- `rifiutato` - Order rejected (recipe doesn't exist)
- `rifornito` - Inventory restocked
- `camioncino vuoto` - Delivery truck is empty
- `<time> <recipe> <quantity>` - Order loaded on truck
- `errore` - Unknown command

## Algorithm Highlights

### Hash Function
Uses DJB2 algorithm for string hashing with good distribution properties.

### FIFO Inventory Management
Batches are stored sorted by expiration date, ensuring oldest ingredients are consumed first to minimize waste.

### Order Processing
1. Check if all ingredients are available
2. If yes → prepare immediately → add to ready queue
3. If no → add to waiting queue
4. When new inventory arrives → recheck all waiting orders

### Delivery Optimization
Orders are loaded onto trucks sorted by weight (heaviest first) until capacity is reached.

## Compilation

```bash
gcc -Wall -Werror -std=gnu11 -O2 main.c -o main
```

## Performance Characteristics

- **Time Complexity**:
  - Recipe lookup: O(1) average
  - Order processing: O(n × m) where n = ingredients, m = batches per ingredient
  - Warehouse cleanup: O(b) where b = total batches
  
- **Space Complexity**: O(r + b + o) where:
  - r = number of recipes
  - b = number of batches
  - o = number of orders

## Design Decisions

### Hash Table Size
Uses prime number 10007 for better distribution and fewer collisions.

### Separate Chaining
Hash collisions are resolved using linked lists at each table position.

### Total Ingredient Tracking
Maintains separate totals for quick availability checks without iterating through all batches.

### Memory Management
All dynamically allocated memory is properly freed (cleanup code provided but commented out in main for performance).

## Example Usage

```
3 100
aggiungi_ricetta Pizza
2
Farina 200
Pomodoro 100
rifornimento Farina 1000 10 Pomodoro 500 8
ordine Pizza 2
```

Output:
```
aggiunta
rifornito
accettato
3 Pizza 2
```

## Author

Created for Algorithms and Informatics Principles class with strict memory and runtime requirements.

## License

Educational project - free to use and modify.
