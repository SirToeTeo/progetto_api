# Restaurant Order Management System



[![Specification](https://img.shields.io/badge/Spec-PDF-blue?style=for-the-badge&logo=adobeacrobat&logoColor=white)](https://github.com/SirToeTeo/progetto_api/blob/main/pdf/Specifica_2023_2024.pdf)
[![Presentation](https://img.shields.io/badge/Presentation-PDF-orange?style=for-the-badge&logo=adobeacrobat&logoColor=white)](https://github.com/SirToeTeo/progetto_api/blob/main/pdf/Presentazione%20PFAPI%202023-2024.pdf)

A C-based order fulfillment system that simulates a restaurant kitchen managing recipes, ingredient inventory, order preparation, and delivery logistics with real-time constraints.

## Overview

This project implements a complete order management pipeline that handles:
- Recipe management (adding/removing recipes with ingredient lists)
- Warehouse inventory with expiration tracking (FIFO)
- Order processing with ingredient availability checking
- Automatic delivery truck scheduling and loading optimization

The system uses efficient hash tables for O(1) average-case lookups and maintains sorted queues for optimal order processing and delivery.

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

## Example Usage
### Compilation

```bash
gcc -Wall -Werror -std=gnu11 -O2 main.c -o main.exe
```


### Running the simulation

Using one of the already provided input files 
```bash
./main.exe < ./input/example.txt
```

Or with a custom input:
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

